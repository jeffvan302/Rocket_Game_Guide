#include "tests/trainer.h"
#include <iostream>
#include "src/scope.h"
#include <QQuickStyle>
int gui(int argc,char **argv){
    QQuickStyle::setStyle("Basic");
    QGuiApplication app(argc,argv);
    QCoreApplication::setOrganizationName("RocketGameGuide");
    auto args=app.arguments();
    Desk control;
    desk=&control;
    qmlRegisterType<Scope>("Orbit",1,0,"Scope");
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("lab",desk);
    engine.load(QUrl("qrc:/ui/Main.qml"));
    if(engine.rootObjects().isEmpty())return 2;
    auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if(args.contains("--load"))control.load(QUrl::fromLocalFile(QFileInfo(args.value(args.indexOf("--load")+1)).absoluteFilePath()));
    if(args.contains("--preview")){
        auto path=args.value(args.indexOf("--preview")+1);
        QTimer::singleShot(650,&app,[&,path]{
            auto frame=window->grabWindow();app.exit(frame.save(path)?0:3);
        });
    }
    if(args.contains("--ui-test")){
        QTimer::singleShot(300,&app,[&]{
            auto cfg=control.config();cfg["generations"]=15;cfg["games"]=32;
            control.begin(cfg);
        });
        QTimer::singleShot(1450,&app,[&]{
            window->grabWindow().save("training.png");
            control.interrupt(1);
        });
        QTimer::singleShot(4500,&app,[&]{
            std::cout<<control.message.toStdString()<<" "<<control.session.flights<<" flights "<<control.recent.size()<<" traces"<<std::endl;
            app.exit(!control.running&&control.session.flights&&control.recent.size()==15?0:4);
        });
    }
    return app.exec();
}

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
        if(argc<2||QString(argv[1])=="gui"||QString(argv[1])=="--load"){
            DWORD ids[2];
            if(GetConsoleProcessList(ids,2)==1)FreeConsole();
            return gui(argc,argv);
        }
        QCoreApplication app(argc,argv);
        if(app.arguments().value(1)=="--worker"&&argc==5)return worker(app.arguments());
        return cli(app.arguments());
    }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
