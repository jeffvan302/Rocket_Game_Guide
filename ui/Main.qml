import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import Orbit

ApplicationWindow {
    id: root
    title: "Orbit  /  Rocket Learning Lab"
    width: Qt.application.arguments.indexOf("--preview")>=0 || Qt.application.arguments.indexOf("--ui-test")>=0 || Qt.application.arguments.indexOf("--design-test")>=0 ? 1380 : Math.max(1080,Math.min(1440,Screen.desktopAvailableWidth-40))
    height: Qt.application.arguments.indexOf("--preview")>=0 || Qt.application.arguments.indexOf("--ui-test")>=0 || Qt.application.arguments.indexOf("--design-test")>=0 ? 880 : Math.max(660,Math.min(920,Screen.desktopAvailableHeight-56))
    minimumWidth: 1080
    minimumHeight: 660
    property bool profiling: Qt.application.arguments.indexOf("--profile")>=0
    flags: profiling ? Qt.Tool | Qt.WindowDoesNotAcceptFocus | Qt.WindowTransparentForInput : Qt.Window
    x: profiling ? -24000 : Math.max(0,(Screen.width-width)/2)
    y: profiling ? -24000 : Math.max(0,(Screen.height-height)/2)
    visible: true
    color: "#090f1a"
    font.family: "Segoe UI"
    font.pixelSize: 13
    readonly property color bright: "#eaf2ff"
    readonly property color faint: "#92a4bf"
    readonly property color aqua: "#5ce8cc"
    readonly property color peach: "#ffb076"
    readonly property color borderTone: "#243149"
    readonly property var stats: lab.data
    readonly property bool busy: stats.running
    readonly property bool locked: busy || stats.testing || stats.evaluating
    readonly property bool testMode: stats.testMode
    readonly property var report: stats.trial
    readonly property bool hasReport: !!report.source
    readonly property int panelLimit: Math.floor(Math.min(width*.48,width-(width<1240?252:282)-56-440))
    property int speed: 100
    onSpeedChanged: lab.playbackSpeed(speed)
    property string gravityList: "6.8, 7.4, 8, 8.75, 9.5"
    function setLevels(value) { gravityList=value; results.visible=false }
    function score(x) { return typeof x === "number" ? x.toFixed(1) : "—" }
    property var draft: ({})
    readonly property int mode: stats.viewMode
    readonly property int amount: stats.historySize
    property bool best: false
    property bool designing: Qt.application.arguments.indexOf("--design") >= 0
    readonly property bool feature: stats.highlight
    property int tab: 0
    property int netWidth: 288
    property int designWidth: 366
    property string editNote: ""
    function reload() {
        draft = JSON.parse(JSON.stringify(lab.config))
        editNote = ""
    }
    function select() { lab.view(mode, amount, best, feature) }
    function edit(k,v) { draft[k]=v; editNote="Unapplied edits" }
    function pct(x) {
        if (typeof x !== "number") return "—"
        // Keep rare misses and rare landings visible in long tests.
        if (x > 0 && x < 0.0005) return "<0.1%"
        if (x < 1 && x >= 0.9995) return x >= 0.99995 ? ">99.99%" : (100*x).toFixed(2)+"%"
        return (100*x).toFixed(1)+"%"
    }
    Component.onCompleted: {reload(); select(); designer.restore()}
    function openExample() {
        lab.loadExample()
        designing=false
        tab=1
        gravityList="6.8, 7.4, 8, 8.75, 9.5"
        results.visible=true
        lab.checkGravity(testLevels.text)
    }
    function useDesign() {
        if (lab.apply(Object.assign({},draft,designer.patch),true)) designing=false
    }
    Connections {
        target: lab
        function onConfigured() {
            root.reload()
            if(root.best&&!stats.bestGen) { root.best=false;root.select() }
        }
        function onReplaced() { designer.restore();root.best=false;root.select() }
    }

    component Txt: Text {
        color: root.bright
        font.family: "Segoe UI"
        font.pixelSize: 13
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    component Cap: Txt {
        color: root.faint; font.pixelSize: 11
        font.weight: Font.DemiBold; font.letterSpacing: 1.05
    }
    component Card: Rectangle {
        color: "#101a2a"; radius: 12
        border.color: root.borderTone
    }
    component Key: Button {
        id: btn
        property bool accent: false
        property bool selected: false
        property bool small: false
        property bool danger: false
        implicitHeight: small ? 28 : 36
        implicitWidth: label.implicitWidth+(small ? 18 : 26)
        opacity: enabled ? 1 : (accent ? .77 : .49)
        hoverEnabled: true
        background: Rectangle {
            radius: 7
            color: btn.accent ? (btn.down ? "#35b6a2" : btn.hovered ? "#91f6e0" : root.aqua)
                : btn.selected ? "#214047" : btn.down ? "#2e4260" : btn.hovered ? "#263752" : "#18263a"
            border.color: btn.activeFocus ? root.bright : btn.selected ? "#32776d" : btn.accent ? root.aqua : "#2b3b52"
        }
        contentItem: Txt {
            id: label
            text: btn.text; horizontalAlignment: Text.AlignHCenter
            color: btn.accent ? "#062a2c" : btn.selected ? root.aqua : btn.danger ? "#ff9785" : root.bright
            font.pixelSize: btn.small ? 12 : 13; font.weight: Font.DemiBold
        }
    }
    component Entry: TextField {
        id: field
        implicitHeight: 29
        padding: 5; leftPadding: 8; rightPadding: 8
        font.family: "Consolas";font.pixelSize: 13
        color: root.bright; selectionColor: "#246c67";selectByMouse: true
        horizontalAlignment: TextInput.AlignRight
        background: Rectangle {radius: 5; color:"#0b1322"; border.color: field.activeFocus?root.aqua:root.borderTone}
    }
    component Metric: ColumnLayout {
        property string title
        property string number
        property color ink: root.bright
        spacing: 2
        Layout.fillWidth: true
        Cap {text: parent.title}
        Txt {text: parent.number; color:parent.ink; font.pixelSize:22; font.weight:Font.DemiBold}
    }
    component Divider: Rectangle {color: root.borderTone; Layout.preferredHeight:1; Layout.fillWidth:true}

    property bool closingConfirmed: false
    onClosing: (event) => {
        if(!closingConfirmed && (stats.running || stats.dirty || editNote.length>0 || designer.modified)){
            event.accepted=false
            discard.whenClosing=true
            discard.open()
        }
    }
    Dialog {
        id: discard
        property bool whenClosing: false
        property bool example:false
        title: whenClosing ? "Exit without saving?" : "Load another session?"
        anchors.centerIn: parent; modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label {text: "Unsaved training and edits will be lost. Cancel to save first."}
        onAccepted: {
            if(whenClosing){root.closingConfirmed=true;root.close()}
            else if(example) root.openExample()
            else openFile.open()
        }
    }
    FileDialog { id: saveFile; title:"Save session"; nameFilters:["Orbit sessions (*.orbit)"]; fileMode:FileDialog.SaveFile; defaultSuffix:"orbit"; onAccepted:lab.save(selectedFile) }
    FileDialog { id: openFile; title:"Load session"; nameFilters:["Orbit sessions (*.orbit)"]; onAccepted:lab.load(selectedFile) }
    Dialog {
        id: reset; anchors.centerIn: parent
        modal:true; title:"Start a fresh session?"
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label { text:"Current weights and history will be cleared. Save first to keep them." }
        property bool fromDesign:false
        onAccepted: {
            if(fromDesign) root.useDesign()
            else lab.apply(root.draft,true)
        }
    }
    ColumnLayout {
        anchors.fill:parent; anchors.margins:16;spacing:12
        RowLayout {
            Layout.fillWidth:true; Layout.preferredHeight:45; spacing:12
            Canvas {
                Layout.preferredWidth:42;Layout.preferredHeight:42
                onPaint:{
                    let q=getContext("2d")
                    q.translate(21,21);q.rotate(-0.57);q.strokeStyle="#5ce8cc";q.lineWidth=2.7
                    q.beginPath();q.arc(0,0,13,0,2*Math.PI);q.stroke()
                    q.scale(1,.32);q.beginPath();q.arc(0,0,21,0,2*Math.PI);q.stroke();q.resetTransform()
                }
            }
            Txt {text:"ORBIT";font.pixelSize:23;font.letterSpacing:4;font.weight:Font.Bold}
            Rectangle {Layout.preferredWidth:1;Layout.preferredHeight:24;color:root.borderTone}
            Txt {text:"Rocket Learning Lab";font.pixelSize:15;color:root.faint}
            Item {Layout.fillWidth:true}
            Cap {text:"CPU   /   PPO";color:root.aqua}
            Key {text:"Sky motion";checkable:true;checked:true;selected:checked;onToggled:lab.animateSky(checked)}
            Key {checked:Qt.application.arguments.indexOf("--mesh")>=0;text:checked?"3D hull":"2D hull";checkable:true;selected:checked;onToggled:lab.render3D(checked)}
            Key {text:"New";enabled:!root.locked&&!designer.modified;onClicked:{reset.fromDesign=false;reset.open()}}
            Key {text:"Load";enabled:!root.locked;onClicked:{
                if(stats.dirty||root.editNote.length>0||designer.modified){discard.whenClosing=false;discard.example=false;discard.open()}
                else openFile.open()
            }}
            Key {text:stats.saving?"Saving…":root.busy?"Pause + save":"Save session";enabled:!stats.evaluating && !stats.testing && !stats.saving && !root.editNote;onClicked:saveFile.open()}
        }
        RowLayout {
            Layout.fillWidth:true;Layout.fillHeight:true;spacing:12
            Card {
                Layout.preferredWidth:root.width<1240?252:282;Layout.fillHeight:true
                ColumnLayout {
                    anchors.fill:parent;anchors.margins:15;spacing:10
                    RowLayout {
                        Key {objectName:"trainMode";text:"Train";selected:!root.testMode;Layout.fillWidth:true;enabled:!root.locked;onClicked:lab.setTestMode(false)}
                        Key {objectName:"testMode";text:"Test";selected:root.testMode;Layout.fillWidth:true;enabled:!root.locked;onClicked:lab.setTestMode(true)}
                    }
                    ColumnLayout {
                        visible:root.testMode; Layout.fillWidth:true;Layout.fillHeight:true;spacing:8
                        Key {
                            objectName:"runTest"
                            Layout.fillWidth:true;Layout.preferredHeight:41
                            accent:!stats.evaluating;danger:stats.evaluating
                            enabled:stats.evaluating ? !stats.stoppingTest : !root.locked && !root.editNote && !!levels.text.trim() && !!seed.text.trim()
                            text:stats.stoppingTest?"Stopping…":stats.evaluating?"■   Stop test":"▶   Start test"
                            onClicked:stats.evaluating ? lab.stopTest() : lab.startTest(levels.text,seed.text)
                        }
                        Txt {
                            Layout.fillWidth:true;wrapMode:Text.Wrap;elide:Text.ElideNone;font.pixelSize:12
                            color:root.editNote?root.peach:root.faint
                            text:root.editNote?"Apply edits in Train before testing.":designer.modified?"Testing the applied model. Design edits are excluded.":"Fresh flights with fixed weights."
                        }
                        Divider {}
                        Cap {text:"CONTROLLER"}
                        RowLayout {
                            enabled:!stats.evaluating
                            Key {small:true;Layout.fillWidth:true;text:"Current";selected:!root.best;onClicked:{root.best=false;root.select()}}
                            Key {small:true;Layout.fillWidth:true;text:"Best";selected:root.best;enabled:!!stats.bestGen;onClicked:{root.best=true;root.select()}}
                        }
                        Txt {text:!stats.bestGen?"Best available after a full generation":root.best?"Best  ·  generation "+stats.bestGen:"Current  ·  update "+stats.updates;color:root.faint;font.pixelSize:12}
                        Cap {text:"GRAVITY LEVELS"}
                        Entry {
                            id:levels;objectName:"continuousLevels";Layout.fillWidth:true;enabled:!stats.evaluating
                            horizontalAlignment:TextInput.AlignLeft
                            Accessible.name:"Continuous test gravity levels"
                            text:root.gravityList
                            onTextEdited:root.setLevels(text)
                        }
                        RowLayout {
                            Txt {text:"Test seed";Layout.fillWidth:true}
                            Entry {id:seed;Layout.preferredWidth:100;text:"99";enabled:!stats.evaluating;Accessible.name:"Test seed"}
                        }
                        Divider {}
                        Txt {
                            visible:!root.hasReport; Layout.fillWidth:true;wrapMode:Text.Wrap;elide:Text.ElideNone
                            text:"Enter up to 12 different gravities, separated by commas. Each batch adds 8 flights per gravity. Stop any time to review the results."
                            color:root.faint
                        }
                        Item {visible:!root.hasReport;Layout.fillHeight:true}
                        ColumnLayout {
                            visible:root.hasReport;Layout.fillWidth:true;Layout.fillHeight:true;spacing:5
                            RowLayout {
                                Cap {Layout.fillWidth:true;text:stats.testError?"INCOMPLETE":stats.evaluating?"LIVE TEST":"STOPPED";color:stats.testError?root.peach:root.aqua}
                                Txt {text:(report.fps||0).toFixed(1)+" flights/s";font.pixelSize:12}
                            }
                            Txt {text:(report.source||"")+"  ·  seed "+(report.seed??"");font.weight:Font.DemiBold;font.pixelSize:12}
                            Txt {
                                readonly property int partial:(report.done||0)%(report.batchSize||1)
                                color:root.faint;font.pixelSize:12
                                Layout.fillWidth:true;wrapMode:Text.Wrap;elide:Text.ElideNone
                                text:(report.wins||0)+" landed  ·  "+(!stats.evaluating&&!partial?
                                    Math.floor((report.done||0)/(report.batchSize||1))+" full batches":
                                    "Batch "+(Math.floor((report.done||0)/(report.batchSize||1))+1)+"  ·  "+partial+"/"+(report.batchSize||0)+(!stats.evaluating?" partial":""))
                            }
                            ScrollView {
                                id:breakdown;clip:true;Layout.fillWidth:true;Layout.fillHeight:true
                                contentWidth:availableWidth;ScrollBar.horizontal.policy:ScrollBar.AlwaysOff
                                ColumnLayout {
                                    width:breakdown.availableWidth-10;spacing:5
                                    Repeater {
                                        model:report.levels?.length||0
                                        ColumnLayout {
                                            required property int index
                                            readonly property var row:report.levels?.[index]||({})
                                            Layout.fillWidth:true;spacing:3
                                            Divider {}
                                            RowLayout {
                                                Txt {text:"G  "+row.gravity;Layout.fillWidth:true;font.weight:Font.DemiBold}
                                                Txt {text:row.wins+" / "+row.done;color:root.faint;font.family:"Consolas";font.pixelSize:12}
                                                Txt {text:root.pct(row.rate);color:root.aqua;horizontalAlignment:Text.AlignRight;Layout.preferredWidth:54;font.weight:Font.DemiBold}
                                            }
                                            Txt {text:"Peak  "+root.score(row.peak)+"     Mean  "+root.score(row.mean);font.pixelSize:12;color:root.faint}
                                        }
                                    }
                                }
                            }
                        }
                    }
                    ColumnLayout {
                        visible:!root.testMode;Layout.fillWidth:true;Layout.fillHeight:true;spacing:10
                        Key {
                            Layout.fillWidth:true;Layout.preferredHeight:41;accent:true
                            enabled:!root.locked&&!(root.designing&&designer.modified)
                            text:stats.testing?"Checking gravities…":root.designing&&designer.modified&&!root.busy?"Build or revert design":root.busy?"Training…":stats.gen?"▶   Resume training":"▶   Start training"
                            onClicked:lab.begin(root.draft)
                        }
                        RowLayout {
                            Key { Layout.fillWidth:true;text:"Ⅱ  Pause"; enabled:root.busy&&stats.state==="Training";onClicked:lab.interrupt(1)}
                            Key { Layout.fillWidth:true;text:"■  Stop";danger:true;enabled:root.busy&&stats.state!=="Stopping";onClicked:lab.interrupt(2)}
                        }
                        Divider {}
                        RowLayout {
                            spacing:4
                            Repeater { model:["Training","Physics","Rewards"]
                                Key {required property int index;required property string modelData
                                    Layout.fillWidth:true;Layout.preferredWidth:1;small:true;text:modelData
                                    selected:index===root.tab;onClicked:root.tab=index
                                }
                            }
                        }
                        ScrollView {
                            id: editor; clip:true
                            Layout.fillHeight:true; Layout.fillWidth:true
                            contentWidth: availableWidth
                            ScrollBar.horizontal.policy:ScrollBar.AlwaysOff
                            enabled: !root.locked
                            opacity: enabled?1:.65
                            Connections {target:root;function onTabChanged(){editor.contentItem.contentY=0}}
                            ColumnLayout {
                                width:editor.availableWidth-10
                                spacing:6
                                RowLayout {
                                    visible:root.tab===0
                                    Cap {text:"NETWORK";Layout.fillWidth:true}
                                    Key {text:"Design  →";small:true;onClicked:root.designing=true}
                                }
                                Txt {
                                    visible:root.tab===0;Layout.fillWidth:true;font.family:"Consolas";font.pixelSize:12
                                    color:root.faint;wrapMode:Text.WrapAnywhere;elide:Text.ElideNone
                                    text:(root.draft.architecture||"Direct")+"  →  2:"+(root.draft.output||"tanh")
                                }
                                Key {
                                    visible:root.tab===0
                                    objectName:"exampleButton"
                                    text:"Load trained Gravity CNN"
                                    Layout.fillWidth:true;small:true
                                    onClicked:{
                                        if(stats.dirty||root.editNote.length>0||designer.modified){
                                            discard.whenClosing=false;discard.example=true;discard.open()
                                        } else root.openExample()
                                    }
                                }
                                RowLayout {
                                    visible:root.tab===1
                                    Txt {text:"Gravity pool";Layout.fillWidth:true}
                                    Key {id:pool;small:true;selected:!!root.draft.multi;text:selected?"Enabled":"Disabled"
                                        onClicked:{let v=Object.assign({},root.draft);v.multi=!v.multi;root.draft=v;root.editNote="Unapplied edits"}
                                    }
                                }
                                Entry {visible:root.tab===1&&pool.selected; Layout.fillWidth:true;text:root.draft.pool||"";onTextEdited:root.edit("pool",text)}
                                ColumnLayout {
                                    visible:root.tab===1
                                    Layout.fillWidth:true;spacing:6
                                    Divider {}
                                    Cap {text:"GRAVITY TEST    /    64 FLIGHTS";font.pixelSize:10}
                                    Txt {text:"Test the active model without training.";color:root.faint;font.pixelSize:11;Layout.fillWidth:true;wrapMode:Text.Wrap;elide:Text.ElideNone}
                                    Entry {
                                        id:testLevels
                                        Layout.fillWidth:true;enabled:!stats.testing
                                        text:root.gravityList
                                        horizontalAlignment:TextInput.AlignLeft
                                        Accessible.name:"Gravity test levels"
                                        onTextEdited:root.setLevels(text)
                                    }
                                    Key {
                                        objectName:"testGravity"
                                        Layout.fillWidth:true;small:true
                                        text:stats.testing?"Testing…":"Test gravity levels"
                                        enabled:!stats.testing && !!testLevels.text.trim()
                                        onClicked:{results.visible=true;lab.checkGravity(testLevels.text)}
                                    }
                                    ColumnLayout {
                                        id:results;Layout.fillWidth:true;spacing:4
                                        RowLayout {
                                            visible:stats.scores.length>0
                                            Repeater {model:["Gravity","Current","Best"]
                                                Txt {required property string modelData;Layout.fillWidth:true;Layout.preferredWidth:1;color:root.faint;font.pixelSize:11;text:modelData}
                                            }
                                        }
                                        Repeater {
                                            model:stats.scores
                                            RowLayout {
                                                required property var modelData
                                                Layout.fillWidth:true
                                                Txt {Layout.fillWidth:true;Layout.preferredWidth:1;text:String(parent.modelData.gravity);font.family:"Consolas"}
                                                Txt {Layout.fillWidth:true;Layout.preferredWidth:1;text:parent.modelData.current+"/64";color:root.aqua;font.family:"Consolas"}
                                                Txt {Layout.fillWidth:true;Layout.preferredWidth:1;text:parent.modelData.best===undefined?"—":parent.modelData.best+"/64";color:root.peach;font.family:"Consolas"}
                                            }
                                        }
                                    }
                                }
                                Divider {visible:root.tab!==2}
                                Repeater {
                                    model:lab.fields
                                    RowLayout {
                                        required property var modelData
                                        visible:modelData.section===["Training","Physics","Rewards"][root.tab]&&!(modelData.key==="gravity"&&pool.selected)
                                        Layout.fillWidth:true
                                        Txt {text:modelData.title;Layout.fillWidth:true; font.pixelSize:12;color:"#bed0e6"}
                                        Entry {
                                            Layout.preferredWidth:85
                                            text:root.draft[modelData.key]===undefined?"":String(root.draft[modelData.key])
                                            onTextEdited:root.edit(modelData.key,text)
                                            ToolTip.visible:hovered
                                            ToolTip.text:modelData.min+" to "+modelData.max
                                        }
                                    }
                                }
                            }
                        }
                        Key {Layout.fillWidth:true;enabled:!root.locked; text:root.tab===1?"Apply physics":"Apply settings";onClicked:lab.apply(root.draft,false)}
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth:true;Layout.fillHeight:true;spacing:10
                Card {
                    Layout.fillWidth:true;Layout.preferredHeight:76
                    RowLayout {
                        anchors.fill:parent;anchors.leftMargin:18;anchors.rightMargin:14
                        Metric {title:testMode?"COMPLETED":"GENERATION";number:testMode?(report.done||0):(stats.gen||0)}
                        Metric {title:testMode?"LANDING RATE":"FLIGHTS";number:testMode?root.pct(report.rate):(stats.flights||0);ink:testMode?root.aqua:root.bright}
                        Metric {title:testMode?"PEAK SCORE":stats.partial?"PARTIAL":"LANDING RATE";number:testMode?root.score(report.peak):root.pct(stats.rate);ink:testMode?root.peach:root.aqua}
                        Metric {title:testMode?"MEAN SCORE":"BEST RATE";number:testMode?root.score(report.mean):root.pct(stats.best);ink:testMode?"#8da4ff":root.peach}
                    }
                }
                Card {
                    Layout.fillWidth:true;Layout.fillHeight:true;Layout.minimumHeight:244
                    ColumnLayout {
                        anchors.fill:parent;anchors.margins:1; spacing:0
                        RowLayout {
                            Layout.fillWidth:true;Layout.preferredHeight:48;Layout.leftMargin:12;Layout.rightMargin:9;spacing:4
                            Rectangle {width:7;height:7;radius:4;color:root.aqua}
                            Txt {Layout.fillWidth:true;text:stats.testing?"Gravity check":stats.evaluating?"Testing":testMode&&hasReport?"Test replay":stats.inspect?"History":stats.state; font.weight:Font.DemiBold;leftPadding:4}
                            Repeater {model:["History","Replay","Both","Off"]
                                Key {required property int index;required property string modelData;small:true;text:modelData
                                    objectName:"viewMode"+index;selected:root.mode===index;onClicked:lab.view(index, root.amount, root.best, root.feature)
                                }
                            }
                        }
                        Scope {panel:0;clip:true;Layout.fillWidth:true;Layout.fillHeight:true}
                        RowLayout {
                            Layout.leftMargin:12;Layout.rightMargin:10;Layout.preferredHeight:39;Layout.fillWidth:true
                            Txt {Layout.fillWidth:true; font.pixelSize:12; color:root.faint
                                text:root.busy||stats.inspect||(testMode&&hasReport) ? (root.mode===3?"Display disabled":stats.wins+" / "+stats.recent+" recent landings") : width<310?"Last: "+stats.last+"    •    "+stats.landed+" landed":"Last: "+stats.last+"    •    "+stats.landed+" landed    "+stats.crash+" crashed    "+stats.lost+" out    "+stats.timeout+" timed out"}
                            Key {objectName:"reviewFlights";small:true;visible:!testMode&&!root.locked&&stats.recent>0;text:stats.inspect?"Watch model":"Review flights";onClicked:lab.examine()}
                            Key {small:true;text:"−";enabled:speed>100;Accessible.name:"Slower playback";onClicked:root.speed-=50}
                            Txt {text:root.speed+"%";Layout.preferredWidth:44; horizontalAlignment:Text.AlignHCenter;font.weight:Font.DemiBold;color:root.aqua}
                            Key {objectName:"faster";small:true;text:"+";enabled:speed<300;Accessible.name:"Faster playback";onClicked:root.speed+=50}
                        }
                    }
                }
                Card {
                    Layout.fillWidth:true;Layout.preferredHeight:root.testMode?Math.min(255,root.height*.30):Math.min(210,root.height*.218)
                    ColumnLayout {
                        anchors.fill:parent;anchors.margins:12;spacing:8
                        RowLayout {
                            Txt {text:root.testMode?"Training  /  Test":"Learning curve";font.weight:Font.DemiBold;Layout.fillWidth:true}
                            Txt {text:"●  Landed";color:root.aqua; font.pixelSize:11}
                            Txt {text:"   ●  Peak score";color:root.peach; font.pixelSize:11}
                            Txt {text:"   ●  Mean score";color:"#8da4ff"; font.pixelSize:11}
                        }
                        GridLayout {
                            id:charts;columns:root.testMode&&width>=560?2:1;columnSpacing:20;rowSpacing:8
                            Layout.fillWidth:true;Layout.fillHeight:true
                            Scope {objectName:"learningPlot";panel:1;Layout.preferredWidth:1;Layout.fillWidth:true;Layout.fillHeight:true}
                            Scope {objectName:"testPlot";visible:root.testMode;panel:3;Layout.preferredWidth:1;Layout.fillWidth:true;Layout.fillHeight:true}
                        }
                    }
                }
            }
            ColumnLayout {
                Layout.preferredWidth:root.designing ? Math.min(root.designWidth, Math.max(316,root.panelLimit)) : Math.min(root.netWidth, Math.max(238,root.panelLimit))
                Layout.maximumWidth:Layout.preferredWidth
                Layout.minimumWidth:Layout.preferredWidth
                Layout.fillHeight:true;spacing:10
                Card {
                    Layout.fillHeight:true;Layout.fillWidth:true
                    ColumnLayout {
                        anchors.fill:parent;anchors.margins:14;spacing:10
                        Txt {text:"Actor network";font.pixelSize:16;font.weight:Font.DemiBold}
                        RowLayout {
                            Key {objectName:"currentTab";text:"Current";enabled:!stats.evaluating||!root.best;small:true;selected:!root.designing&&!root.best;Layout.fillWidth:true;onClicked:{root.designing=false;root.best=false;root.select()}}
                            Key {objectName:"bestTab";text:"Best";small:true;enabled:!!stats.bestGen&&(!stats.evaluating||root.best);selected:!root.designing&&root.best;Layout.fillWidth:true;onClicked:{root.designing=false;root.best=true;root.select()}}
                            Key {objectName:"designTab";text:designer.modified?"Design •":"Design";small:true;selected:root.designing;Layout.fillWidth:true;onClicked:root.designing=true}
                        }
                        Designer {
                            id:designer
                            visible:root.designing
                            Layout.fillWidth:true;Layout.fillHeight:true
                            busy:root.locked
                            onBuild:{
                                reset.fromDesign=true
                                if (stats.dirty || stats.gen) reset.open()
                                else root.useDesign()
                            }
                        }
                        Cap {visible:!root.designing;text:root.best&&stats.bestGen?"GEN "+stats.bestGen+"    /    BEST":"13 INPUTS    /    2 ACTIONS"; font.pixelSize:10}
                        Scope {
                            id: diagram;objectName:"diagram"
                            visible:!root.designing
                            panel:2;Layout.fillHeight:true;Layout.fillWidth:true
                            property var info: ({})
                            function inspectNode() {
                                if (visible && pointer.containsMouse)
                                    info = nodeInfo(pointer.mouseX,pointer.mouseY)
                            }
                            function dismiss() {
                                clearNode()
                                info = {}
                            }
                            onVisibleChanged:if(!visible)dismiss()
                            MouseArea {
                                id:pointer;anchors.fill:parent;acceptedButtons:Qt.NoButton;hoverEnabled:true
                                onPositionChanged:diagram.inspectNode()
                                onExited:diagram.dismiss()
                                cursorShape:diagram.info.title?Qt.WhatsThisCursor:Qt.ArrowCursor
                            }
                            Timer {running:tip.visible;interval:125;repeat:true;onTriggered:diagram.inspectNode()}
                        }
                        RowLayout {
                            visible:!root.designing
                            opacity:tip.visible && tip.height-tip.parent.height>42?0:1
                            Txt {text:"●  Positive";color:root.aqua; font.pixelSize:11}
                            Txt {text:"   ●  Negative";color:"#ff8878"; font.pixelSize:11}
                        }
                        Txt {visible:!root.designing;opacity:tip.visible?0:1;text:"Hover any node to inspect it below";color:root.faint;font.pixelSize:11;Layout.fillWidth:true}
                    }
                    MouseArea {
                        anchors.left:parent.left; anchors.leftMargin:-9;width:13;height:parent.height
                        objectName:"divider";cursorShape:Qt.SizeHorCursor;hoverEnabled:true
                        Rectangle {anchors.centerIn:parent;width:3;height:44;radius:1.5;color:parent.containsMouse?root.aqua:"#4a627c"}
                        property real x0
                        property real w0
                        onPressed:(event)=>{x0=mapToItem(root.contentItem,event.x,0).x;w0=parent.width}
                        onPositionChanged:(event)=>{if(pressed){
                            let w=w0+x0-mapToItem(root.contentItem,event.x,0).x
                            if(root.designing)root.designWidth=Math.max(316,Math.min(root.panelLimit,w))
                            else root.netWidth=Math.max(238,Math.min(root.panelLimit,w))
                        }}
                    }
                }
                Card {
                    visible:!root.designing;Layout.fillWidth:true;Layout.preferredHeight:Math.min(192,root.height*.218)
                    ColumnLayout {
                        anchors.fill:parent;anchors.margins:13;spacing:6
                        Cap {text:"HISTORY SIZE"}
                        RowLayout {
                            Repeater {model:[10,15,20]
                                Key {required property int modelData; small:true;Layout.fillWidth:true;text:modelData+""
                                    objectName:"historySize"+modelData;selected:root.amount===modelData;onClicked:lab.view(root.mode, modelData, root.best, root.feature)}
                            }
                        }
                        Cap {text:"REPLAY SELECTION"}
                        RowLayout {
                            Key {small:true;Layout.fillWidth:true;text:"Latest";selected:!root.feature;onClicked:lab.view(root.mode, root.amount, root.best, false)}
                            Key {small:true;Layout.fillWidth:true;text:"Highlight";selected:root.feature;onClicked:lab.view(root.mode, root.amount, root.best, true)}
                        }
                        Txt {visible:root.height>780;Layout.fillWidth:true; text:root.feature?"Landing first, then highest score":"Most recent completed flight";color:root.faint;font.pixelSize:11}
                    }
                    Rectangle {
                        id:tip;objectName:"nodeTip"
                        visible:diagram.visible && !!diagram.info.title
                        readonly property var dataPoint:diagram.info
                        readonly property bool mapped:!!dataPoint.positions
                        anchors.bottom:parent.bottom; width:parent.width
                        height:Math.max(parent.height,details.implicitHeight+24)
                        color:"#0d1c2c";radius:12;border.color:"#39756f"
                        ColumnLayout {
                            id:details;anchors.centerIn:parent;width:parent.width-24;spacing:5
                            RowLayout {
                                Txt {text:tip.dataPoint.title||"";color:root.aqua;font.weight:Font.DemiBold;Layout.fillWidth:true;wrapMode:Text.Wrap;elide:Text.ElideNone}
                                Txt {
                                    visible:tip.mapped
                                    font.family:"Consolas";color:root.faint
                                    text:tip.mapped?tip.dataPoint.channels+" × "+tip.dataPoint.positions:""
                                }
                            }
                            Txt {
                                text:tip.dataPoint.description||"";visible:!!text
                                Layout.fillWidth:true;wrapMode:Text.Wrap;font.pixelSize:12;elide:Text.ElideNone
                            }
                            Txt {
                                text:tip.dataPoint.value||"";visible:!!text
                                font.family:"Consolas";font.pixelSize:12;color:root.peach;Layout.fillWidth:true
                                wrapMode:Text.Wrap;elide:Text.ElideNone
                            }
                            Txt {
                                visible:tip.mapped;text:tip.dataPoint.selection||""
                                color:root.peach;Layout.fillWidth:true;font.pixelSize:12
                                wrapMode:Text.Wrap;elide:Text.ElideNone
                            }
                            Canvas {
                                id:featureMap;visible:tip.mapped
                                Layout.fillWidth:true;Layout.preferredHeight:48
                                property int channel:tip.dataPoint.channel??-1
                                property int position:tip.dataPoint.position??-1
                                property int rows:tip.dataPoint.channels||0
                                property int cols:tip.dataPoint.positions||0
                                onChannelChanged:requestPaint()
                                onPositionChanged:requestPaint()
                                onRowsChanged:requestPaint()
                                onColsChanged:requestPaint()
                                onVisibleChanged:requestPaint()
                                onPaint:{
                                    let ctx=getContext("2d")
                                    ctx.reset()
                                    if(!cols||!rows)return
                                    let n=Math.min(6,rows)
                                    let first=Math.max(0,Math.min(channel-2,rows-n))
                                    let dx=(width-28)/cols,dy=height/n
                                    ctx.font=(n>4?"9":"10")+"px Consolas"
                                    ctx.textBaseline="middle"
                                    for(let r=0;r<n;++r) {
                                        let active=r+first===channel
                                        if(active||n<=5||((r===0||r===n-1)&&Math.abs(first+r-channel)>1)) {
                                            ctx.fillStyle=active?"#ffb076":"#92a4bf"
                                            ctx.fillText(String(first+r+1),1,(r+.5)*dy)
                                        }
                                        for(let c=0;c<cols;++c) {
                                            ctx.fillStyle=active&&c===position?"#ffb076":active?"#399e97":c===position?"#405776":"#283e59"
                                            ctx.fillRect(28+c*dx,r*dy+1,dx-3,dy-2)
                                        }
                                    }
                                }
                            }
                            Txt {visible:tip.mapped;text:tip.dataPoint.operation||"";font.pixelSize:12;Layout.fillWidth:true;wrapMode:Text.Wrap;elide:Text.ElideNone}
                            Txt {visible:tip.mapped;text:tip.dataPoint.source||"";font.pixelSize:12;color:root.faint;Layout.fillWidth:true;wrapMode:Text.Wrap;elide:Text.ElideNone}
                            Txt {visible:tip.mapped;text:tip.dataPoint.sensors||"";font.pixelSize:12;color:root.faint;Layout.fillWidth:true;wrapMode:Text.Wrap;elide:Text.ElideNone}
                        }
                    }
                }
            }
        }
        RowLayout {
            Layout.preferredHeight:19
            Txt { Layout.fillWidth:true; text:lab.message; color:root.faint;font.pixelSize:12 }
            Txt {text:root.editNote || (stats.dirty ? "Unsaved session" : "");color:root.peach;font.pixelSize:12}
            Cap {text:"ORBIT    /    1.4";font.pixelSize:10}
        }
    }
}
