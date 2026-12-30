"""Run against a separate checkout of the pinned reference. No app dependency."""
import sys, time, csv, pathlib
sys.path.insert(0,sys.argv[1])
from rocket_lander.config import AppConfig
from rocket_lander.training import TrainerSession
from rocket_lander.environment import RocketLanderEnv
import torch
torch.set_num_threads(1)
cfg=AppConfig()
cfg.ppo.games_per_generation=32
env=RocketLanderEnv(cfg.physics,cfg.rewards)
starts=[]
for seed in range(91000,91064):
    env.reset(seed)
    s=env.state
    starts.append([s.x,s.y,s.vx,s.vy,s.angle])
with open('experiments/starts.csv','w',newline='') as out:
    csv.writer(out,lineterminator='\n').writerows(starts)
for seed in range(11,16):
    cfg.ppo.seed=seed
    t=TrainerSession(config=cfg)
    start=time.perf_counter()
    def deadline(report):
        if len(sys.argv)>2 and time.perf_counter()-start>=float(sys.argv[2]):
            t.request_pause()
    results=t.train(generations=150 if len(sys.argv)==2 else 5000,on_generation=deadline)
    elapsed=time.perf_counter()-start
    wins=0
    for i in range(len(starts)):
        obs=env.reset(i+91000)
        while True:
            a=t.model.act_numpy(t.observation_normalizer.normalize(obs),t.device)
            obs,_,done,info=env.step(a)
            if done:
                wins+=int(info['landed'])
                break
    print(seed,round(elapsed,3),sum(x.total_steps for x in results.history),max(x.landing_rate for x in results.history),wins, flush=True)
