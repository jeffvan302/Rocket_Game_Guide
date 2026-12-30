import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: design
    spacing: 9
    signal build()
    property bool busy
    property bool modified: false
    property var patch: ({})
    property var result: ({})
    property string output: "tanh"
    property string topic: "relu"
    readonly property color mint: "#5ce8cc"
    readonly property color muted: "#a2b4ce"
    readonly property var types: ["dense", "conv", "max", "avg"]
    readonly property var names: ["Dense", "Conv 1D", "Max pool", "Avg pool"]
    readonly property var codes: ["relu", "tanh", "elu", "leaky_relu", "selu", "identity"]
    readonly property var titles: ["ReLU", "Tanh", "ELU", "Leaky ReLU", "SELU", "Identity"]
    readonly property var help: ({
        relu: "ReLU keeps positive values and sets negatives to zero. A node that only receives negatives can stop learning.",
        tanh: "Tanh squeezes values into −1 to +1. It fits steering and thrust commands, but flattens at the extremes.",
        elu: "ELU keeps positives and curves negatives toward −1. Small negative signals still affect the result.",
        leaky_relu: "Leaky ReLU passes positives and 1% of each negative input. This keeps a small gradient below zero.",
        selu: "SELU scales both branches of an ELU curve. It can stabilize signal sizes under specific conditions, with no guarantee here.",
        identity: "Identity passes the value through unchanged. Stacking only linear layers cannot learn a curved relationship.",
        dense: "Each node learns one weight per incoming value and a bias. A dense layer flattens any earlier feature maps.",
        conv: "Each filter slides across nearby inputs using shared weights. These sensors have no natural spatial order. Compare with Dense.",
        max: "Max pooling keeps the strongest value in each window per channel. It can discard weaker signals and their positions.",
        avg: "Average pooling blends each window per channel. It smooths signals but can hide peaks or cancel opposite values."
    })
    ListModel { id: rows }
    function refresh() {
        let parts=[]
        for(let i=0;i<rows.count;++i) {
            let row=rows.get(i)
            if(row.kind==="dense") parts.push(row.units+":"+row.fn)
            else if(row.kind==="conv") parts.push("conv:"+row.units+":"+row.span+":"+row.fn)
            else parts.push(row.kind+":"+row.span)
        }
        patch={architecture:parts.join(","),output:output}
        result=lab.describeDesign(Object.assign({},lab.config,patch))
        modified=patch.architecture!==lab.config.architecture || output!==lab.config.output
    }
    function populate(spec,fn) {
        let value=lab.describeDesign({architecture:spec,output:fn})
        if(value.error) return
        rows.clear()
        for(let row of value.rows)
            rows.append({kind:row.kind,units:String(row.units),span:String(row.kernel),fn:row.activation})
        output=fn
        topic=rows.count ? (rows.get(0).kind==="dense" ? rows.get(0).fn : rows.get(0).kind) : fn
        refresh()
        scroller.contentItem.contentY=0
    }
    function restore() { populate(lab.config.architecture,lab.config.output) }
    function add(kind) {
        if(rows.count>=8) return
        let i=0
        while(i<rows.count && (kind==="dense" || rows.get(i).kind!=="dense")) ++i
        rows.insert(i,{kind:kind,units:kind==="dense"?"16":"4",span:kind==="conv"?"3":"2",fn:"relu"})
        topic=kind
        refresh()
        Qt.callLater(function(){
            let item=cards.itemAt(i)
            if(item) scroller.contentItem.contentY=Math.max(0,item.y+item.height-scroller.availableHeight)
        })
    }
    component Note: Text {
        font.family:"Segoe UI";font.pixelSize:12;color:design.muted
        verticalAlignment:Text.AlignVCenter
        wrapMode:Text.Wrap
        Layout.fillWidth:true
    }
    component Chip: Button {
        id: chip
        property bool accent:false
        property string hint:""
        hoverEnabled:true
        implicitHeight:29
        implicitWidth:Math.max(25,caption.implicitWidth+14)
        opacity:enabled?1:.4
        background:Rectangle {
            color:chip.accent?design.mint:chip.hovered?"#2e435f":"#1b2b41";radius:6
            border.color:chip.activeFocus?"white":"transparent"
        }
        contentItem:Text {
            id:caption;text:chip.text;horizontalAlignment:Text.AlignHCenter;verticalAlignment:Text.AlignVCenter
            color:chip.accent?"#08252a":"#dbe9fe";font.family:"Segoe UI";font.pixelSize:12;font.weight:Font.DemiBold
        }
        ToolTip.visible:hovered&&hint.length>0
        ToolTip.text:hint
        Accessible.name:hint||text
    }
    component Activation: ComboBox {
        id: picker
        required property string fn
        signal choose(string code)
        model:design.titles
        currentIndex:design.codes.indexOf(fn)
        implicitHeight:29;implicitWidth:112
        hoverEnabled:true
        onHoveredChanged:if(hovered) design.topic=fn
        onActiveFocusChanged:if(activeFocus) design.topic=fn
        onActivated:(i)=>{design.topic=design.codes[i];choose(design.topic)}
        background:Rectangle {radius:5;color:"#0c1727";border.color:picker.activeFocus?design.mint:"#30425c"}
        contentItem:Text {
            leftPadding:7;rightPadding:17;verticalAlignment:Text.AlignVCenter;color:"#e3efff"
            font.family:"Segoe UI";font.pixelSize:12;text:picker.displayText
        }
        indicator:Text {x:picker.width-16;y:(picker.height-height)/2;color:design.mint;text:"▾"}
        delegate:ItemDelegate {
            required property int index
            required property string modelData
            width:picker.width;height:29;hoverEnabled:true
            background:Rectangle {color:parent.hovered?"#235053":"#192942"}
            contentItem:Text {text:modelData;color:"#e3efff";font.pixelSize:12;verticalAlignment:Text.AlignVCenter}
            onHoveredChanged:if(hovered) design.topic=design.codes[index]
        }
        popup.background:Rectangle {color:"#192942";border.color:"#36536a";radius:6}
    }
    component Count: TextField {
        id:number
        implicitWidth:46;implicitHeight:29;padding:4;horizontalAlignment:TextInput.AlignHCenter
        selectByMouse:true;font.family:"Consolas";font.pixelSize:13;color:"white"
        validator:RegularExpressionValidator {regularExpression:/[0-9]{1,3}/}
        background:Rectangle {radius:5;color:"#0c1727";border.color:number.activeFocus?design.mint:"#30425c"}
    }
    RowLayout {
        Note {text:"Presets";color:design.mint;font.weight:Font.DemiBold}
        Chip {text:"Dense";hint:"Try the original dense design";onClicked:design.populate("8:relu,40:relu,8:relu","tanh")}
        Chip {objectName:"cnn";text:"Try CNN";hint:"Try convolution and max pooling";onClicked:design.populate("conv:4:3:relu,max:2,16:tanh","tanh")}
        Chip {objectName:"gravityPreset";text:"Gravity CNN";hint:"Copy the example layout with fresh weights. Train on one gravity first.";onClicked:design.populate(lab.gravityLayout,"tanh")}
    }
    ScrollView {
        id:scroller
        clip:true;Layout.fillWidth:true;Layout.fillHeight:true
        contentWidth:availableWidth
        ScrollBar.horizontal.policy:ScrollBar.AlwaysOff
        ColumnLayout {
            width:scroller.availableWidth-10;spacing:7
            Repeater {
                id:cards
                model:rows
                Rectangle {
                    id:card
                    required property int index
                    required property string kind
                    required property string units
                    required property string span
                    required property string fn
                    readonly property bool pooling:kind==="max"||kind==="avg"
                    readonly property var shape:design.result.rows?design.result.rows[index]:null
                    Layout.fillWidth:true;implicitHeight:kind==="conv"?106:76
                    color:"#162338";radius:8;border.color:"#253853"
                    ColumnLayout {
                        anchors.fill:parent;anchors.margins:8;spacing:3
                        RowLayout {
                            spacing:3
                            Note {
                                color:"#e8f0ff";font.weight:Font.DemiBold
                                text:(card.index+1)+"   "+design.names[design.types.indexOf(card.kind)]
                                HoverHandler {onHoveredChanged:if(hovered) design.topic=card.kind}
                            }
                            Note {
                                text:card.shape?(card.kind==="dense"?card.shape.parameters+" params":card.shape.units+" × "+card.shape.positions):""
                                horizontalAlignment:Text.AlignRight;font.pixelSize:11;rightPadding:4
                            }
                            Chip {text:"↑";implicitHeight:23;enabled:card.index>0;hint:"Move up";onClicked:{rows.move(card.index,card.index-1,1);design.refresh()}}
                            Chip {text:"↓";implicitHeight:23;enabled:card.index+1<rows.count;hint:"Move down";onClicked:{rows.move(card.index,card.index+1,1);design.refresh()}}
                            Chip {text:"×";implicitHeight:23;hint:"Remove layer";onClicked:{rows.remove(card.index);design.refresh()}}
                        }
                        RowLayout {
                            Note {text:card.pooling?"Window":card.kind==="conv"?"Filters":"Nodes"}
                            Count {
                                objectName:"units"+card.index
                                text:card.pooling?card.span:card.units
                                Accessible.name:"Layer "+(card.index+1)+" size"
                                onTextEdited:{rows.setProperty(card.index,card.pooling?"span":"units",text);design.refresh()}
                                onActiveFocusChanged:if(activeFocus)design.topic=card.kind
                            }
                            Activation {
                                objectName:"activation"+card.index
                                visible:!card.pooling;fn:card.fn
                                onChoose:(code)=>{rows.setProperty(card.index,"fn",code);design.refresh()}
                            }
                            Note {visible:card.pooling;text:"Stride = window";horizontalAlignment:Text.AlignRight}
                        }
                        RowLayout {
                            visible:card.kind==="conv"
                            Note {text:"Kernel"}
                            Count {
                                text:card.span;Accessible.name:"Kernel width"
                                onTextEdited:{rows.setProperty(card.index,"span",text);design.refresh()}
                                onActiveFocusChanged:if(activeFocus)design.topic="conv"
                            }
                            Note {text:"Stride 1";horizontalAlignment:Text.AlignRight}
                        }
                    }
                }
            }
            RowLayout {
                Note {text:"2 outputs   ·   Actor";color:design.mint}
                Activation {fn:design.output;onChoose:(code)=>{design.output=code;design.refresh()}}
            }
            Note {
                visible:design.output==="relu"
                color:"#ffb076"
                text:"ReLU cannot command a left turn or less than half thrust during evaluation. Try Tanh for both directions."
            }
            Note {
                visible:design.patch.architecture===lab.gravityLayout
                text:"Training recipe • Seed 7, 24 flights. Start with 80 generations at 9.5, then resume for 70 with the 6.8, 8, 9.5 pool."
                color:design.mint
            }
            Note {text:"The critic uses the same hidden layout with its own weights and one linear output.";font.pixelSize:11}
        }
    }
    RowLayout {
        spacing:4
        Repeater {
            model:["+ Dense","+ Conv","+ Max","+ Avg"]
            Chip {
                required property int index
                required property string modelData
                Layout.fillWidth:true;enabled:rows.count<8;text:modelData
                hint:"Add "+design.names[index]
                onClicked:design.add(design.types[index])
            }
        }
    }
    Rectangle {
        Layout.fillWidth:true;implicitHeight:Math.max(84,lesson.implicitHeight+18)
        radius:8;color:"#0c1626"
        RowLayout {
            anchors.fill:parent;anchors.margins:9;spacing:10
            Canvas {
                id:plot
                Layout.preferredWidth:64;Layout.preferredHeight:58
                property string code:design.topic
                visible:design.codes.indexOf(code)>=0
                onCodeChanged:requestPaint()
                onPaint:{
                    let ctx=getContext("2d")
                    ctx.reset()
                    ctx.strokeStyle="#384b64";ctx.lineWidth=1;ctx.beginPath()
                    ctx.moveTo(0,29);ctx.lineTo(64,29);ctx.moveTo(32,0);ctx.lineTo(32,58);ctx.stroke()
                    ctx.strokeStyle="#5ce8cc";ctx.lineWidth=2;ctx.beginPath()
                    for(let i=0;i<=64;++i) {
                        let x=(i-32)/10
                        let y=code==="relu"?Math.max(0,x):code==="tanh"?Math.tanh(x):
                              code==="leaky_relu"?Math.max(x,.01*x):code==="elu"?(x>0?x:Math.exp(x)-1):
                              code==="selu"?1.050701*(x>0?x:1.6732632*(Math.exp(x)-1)):x
                        if(i===0)ctx.moveTo(i,29-10*y)
                        else ctx.lineTo(i,29-10*y)
                    }
                    ctx.stroke()
                }
            }
            Note {id:lesson;text:design.help[design.topic]||"";color:"#bfd1ea"}
        }
    }
    Note {
        color:design.result.error?"#ffae88":design.muted
        text:design.result.error || (design.result.parameters+" actor parameters   ·   "+(design.modified?"Draft":"In use"))
    }
    RowLayout {
        Chip {text:"Revert";enabled:design.modified;onClicked:design.restore()}
        Chip {objectName:"buildDesign";text:design.busy?"Pause to build":"Build new network";accent:true;Layout.fillWidth:true
            enabled:!design.busy&&!design.result.error&&design.modified;onClicked:design.build()}
    }
}
