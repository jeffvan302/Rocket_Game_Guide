#include "src/trainer.h"
#include <iostream>
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    try{
        cpuInit();
        auto args=app.arguments();
        auto opt=[&](QString key,QString fallback=QString()){
            int i=args.indexOf("--"+key);if(i<0)return fallback;
            require(i+1<args.size(),"Missing "+key);
            return args[i+1];
        };
        bool smoke=args.value(1)=="smoke-test";
        if(smoke) qInfo()<<kernelTest();
        Settings c;
        Object cfg=c.json();
        for(auto key:cfg.keys())if(args.contains("--"+key))cfg[key]=opt(key);
        if(smoke){cfg["generations"]=2;cfg["games"]=4;}
        Session s{Settings(cfg)};
        Trainer t{s};t.capacity=opt("capture").toInt();
        QElapsedTimer clock;clock.start();
        for(int i=0;i<s.c.generations;i++){
            t.generation();
            if(i==0||i%25==24||i+1==s.c.generations)std::cout<<s.history.size()<<" "<<clock.elapsed()<<"ms "<<s.steps<<" steps best "<<s.best()->report["rate"].toDouble()<<std::endl;
        }
        if(!opt("evaluate").isEmpty())std::cout<<"Landings "<<evaluate(s,opt("evaluate"))<<" best "<<evaluate(s,opt("evaluate"),true)<<std::endl;
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
