"""Compare native and Python PPO updates over the same C++ collector, CPU only."""
from pathlib import Path
import ctypes as C
import os
import sys
# Preload the same VC runtime as the deployed Qt application before conda's DLLs.
crt = C.WinDLL(str(Path("dist/Orbit/msvcp140.dll").resolve()))
qt_core = C.WinDLL(str(Path("dist/Orbit/Qt6Core.dll").resolve()))
import torch

torch.set_num_threads(1)
torch.set_num_interop_threads(1)
qt = os.add_dll_directory(os.environ["QTDIR"] + "/bin")
lib = C.CDLL(str(Path("build/Compare.dll").resolve()))
I = C.c_int
F = C.POINTER(C.c_float)
CALL = C.CFUNCTYPE(I, F, I, F, I, C.POINTER(I), I)
lib.measure.argtypes = [I, I, CALL, C.POINTER(C.c_double)]
lib.measure.restype = C.c_double

def view(ptr, n):
    return torch.frombuffer((C.c_float * n).from_address(C.addressof(ptr.contents)), dtype=torch.float32)

def python_update():
    m = v = None
    count = 0

    @CALL
    def update(ptr, size, data, n, order, epochs):
        nonlocal m, v, count
        try:
            p = view(ptr, size).requires_grad_()
            if m is None:
                m, v = torch.zeros_like(p), torch.zeros_like(p)
            rollout = view(data, 20*n).view(n,20)
            adv = rollout[:,18].double()
            rollout[:,18] = ((adv-adv.mean())/(adv.var(unbiased=False)+1e-8).sqrt()).float()
            indices = torch.frombuffer((I*(epochs*n)).from_address(C.addressof(order.contents)),
                                       dtype=torch.int32).view(epochs,n)
            for idx in indices:
                for batch in rollout[idx].split(256):
                    offset = 0
                    def forward(outputs):
                        nonlocal offset
                        x = batch[:,:13]
                        for i, width in enumerate((8,40,8,outputs)):
                            length = x.size(1)*width
                            w = p[offset:offset+length].view(width,-1)
                            offset += length
                            x = torch.nn.functional.linear(x,w,p[offset:offset+width])
                            offset += width
                            if i<3:
                                x = x.relu()
                        return x
                    mean = forward(2).tanh()
                    values = forward(1).squeeze(1)
                    logs = p[-2:]
                    z = (batch[:,13:15]-mean)/logs.exp()
                    logp = (-.5*z.square()-logs-.9189385332).sum(1)
                    ratio = (logp-batch[:,16]).clamp(-20,20).exp()
                    advantage = batch[:,18]
                    gain = torch.minimum(ratio*advantage,ratio.clamp(.8,1.2)*advantage).mean()
                    loss = -gain+.7*(values-batch[:,19]).square().mean()-.005*logs.sum()
                    grad, = torch.autograd.grad(loss,p)
                    with torch.no_grad():
                        norm = grad.norm().item()
                        if norm>.7:
                            grad.mul_(.7/(norm+1e-9))
                        count += 1
                        m.mul_(.9).add_(grad,alpha=.1)
                        v.mul_(.999).addcmul_(grad,grad,value=.001)
                        p.addcdiv_(m,(v/(1-.999**count)).sqrt_().add_(1e-8),value=-.0003/(1-.9**count))
                        p[-2:].clamp_(-7,1.61)
            return 0
        except Exception:
            import traceback
            traceback.print_exc()
            return 1
    return update

for n in (1,int(sys.argv[1]) if len(sys.argv)>1 else 150):
    for seed in (11,12,13):
        for method in ("native","python"):
            out = (C.c_double*4)()
            seconds = lib.measure(seed,n,python_update() if method=="python" else CALL(),out)
            assert seconds>0
            print(n,seed,method,round(seconds,4),*out,flush=True)
