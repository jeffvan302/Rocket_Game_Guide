#include "../src/flight.h"
#include <iostream>
int main(){
    Settings c;Random r(1);
    Flight f(c,r);
    f.x=f.u=f.v=f.a=0; f.y=50;
    f.step(c,{-1,0});
    require(abs(f.y-49.905)<1e-8 && f.observe(c).size()==13,"free fall");
    std::cout<<"After 0.1 s from 50 m: "<<f.y<<" m\n";
    for(int outcome=1;outcome<=4;outcome++){
        Flight t(c,r);
        t.x=t.a=t.u=t.v=0;t.y=c.length/2+.01;
        if(outcome==2)t.x=20;
        if(outcome==3){t.x=70;t.y=20;}
        if(outcome==4){t.n=c.steps-1;t.y=20;}
        t.step(c,{-1,0});
        require(t.result==outcome,"terminal result");
    }
    Settings multi(Object{{"multi",true},{"pool","6,9"}});
    for(int i=0;i<100;i++){Flight test(multi,r);require(test.g==6||test.g==9,"pool");}
    for(auto bad:{Object{{"low",140}},Object{{"multi",true},{"pool","1,-3"}},Object{{"pad",120}}}){
        try{Settings test(bad);return 1;}catch(std::runtime_error &){}
    }
    std::cout<<"Flight checks passed\n";
}
