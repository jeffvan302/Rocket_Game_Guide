#include "tests/trainer.h"
#include <iostream>

int cli(QStringList args){
    auto opt=[&](QString key,QString fallback=QString()){
        int i=args.indexOf("--"+key);if(i<0)return fallback;
        require(i+1<args.size(),"Missing "+key);
        return args[i+1];
    };
    if(args.value(1)=="smoke-test"){
        regression();
        std::cout<<"CPU kernel, flight history, PPO, selection, restart, partial stop and save checks passed"<<std::endl;
        return 0;
    }
    if(args.value(1)=="--help"){
        std::cout<<"Orbit [gui | smoke-test | headless-train] [--load PATH] [--save PATH] [--config JSON] [--generations N] [--games N] [--seed N] [--evaluate CSV]"<<std::endl;
        return 0;
    }
    require(args.value(1)=="headless-train","Unknown mode. Run --help");
    QString load=opt("load");
    Session s=load.isEmpty()?Session(Settings{}):restore(readJson(load));
    auto cfg=s.c.json();
    if(!opt("config").isEmpty()){
        auto patch=readJson(opt("config"));
        for(auto k:patch.keys())cfg[k]=patch[k];
    }
    for(int i=2;i<args.size();i+=2){
        QString key=args[i].mid(2);
        require(args[i].startsWith("--")&&i+1<args.size(),"Expected --option value");
        if(cfg.contains(key)){
            if(key=="multi")cfg[key]=args[i+1]=="true";
            else cfg[key]=args[i+1];
        }else require(QStringList{"load","save","config","capture","evaluate","seconds"}.contains(key),"Unknown option "+key);
    }
    Settings next(cfg);
    if(load.isEmpty())s=Session(next);else s.configure(next);
    for(auto w:s.c.warnings)std::cerr<<w.toStdString()<<std::endl;
    Trainer t{s};t.capacity=std::clamp(opt("capture").toInt(),0,20);
    const int seconds=opt("seconds").toInt();
    QElapsedTimer clock;clock.start();
    for(int i=0;i<s.c.generations;i++){
        t.generation();
        bool deadline=seconds>0&&clock.elapsed()>=seconds*1000LL;
        if(i==0||i%25==24||i+1==s.c.generations||deadline)
            std::cout<<"CPU generation "<<s.history.size()<<" "<<clock.elapsed()<<"ms "<<s.steps<<" steps best "<<s.best()->report["rate"].toDouble()<<std::endl;
        if(deadline)break;
    }
    if(!opt("save").isEmpty())saveSession(s,opt("save"));
    if(!opt("evaluate").isEmpty())std::cout<<"Landings "<<evaluate(s,opt("evaluate"))<<" best "<<evaluate(s,opt("evaluate"),true)<<std::endl;
    return 0;
}
int main(int argc,char **argv){
    try{
        cpuInit();
        QCoreApplication app(argc,argv);
        return cli(app.arguments());
    }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
