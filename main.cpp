#include <ATen/ATen.h>
#include <torch/csrc/autograd/autograd.h>
#include <iostream>
int main(){
 auto a=at::ones({10,13});
 auto b=at::ones({13,2}).set_requires_grad(true);
 auto loss=at::matmul(a,b).square().mean();
 loss.backward();
 std::cout<<loss.item<float>()<<" "<<b.grad().mean().item<float>()<<std::endl;
}
