import QtQuick
import QtQuick.Layouts
import "EffectSupport.js" as Support

ColumnLayout {
    id: editor
    property string namePrefix: "list"
    spacing: 6
    // Tiers and the supersample shrink belong to the RTX Video SR families
    // (standard / high bitrate / streaming); double SR takes every SR algorithm.
    readonly property bool srAvailable: Support.available(veyra,"sr")
    readonly property bool fsrSecond: veyra.dualSrEnabled && !deblur && !nis && veyra.dualSrQuality === 5
    readonly property bool finalFsr: fsrSecond || (veyra.videoSrQuality === 5 && !veyra.dualSrEnabled)
    readonly property bool deblur: veyra.srAlgorithmOf(veyra.videoSrQuality) === "rtx-db"
    readonly property bool supported: veyra.srAlgorithmOf(veyra.videoSrQuality).startsWith("rtx") && srAvailable
    readonly property bool secondRtx: veyra.srAlgorithmOf(veyra.dualSrQuality).startsWith("rtx")
    readonly property bool smartSrSupported: veyra.srAlgorithmOf(veyra.videoSrQuality) === "rtx" && srAvailable
    readonly property bool manual: veyra.srPrescale >= 150 && veyra.srPrescale <= 190
    readonly property var targets: [{id:"1",label:"2K"},{id:"2",label:"4K"},{id:"4",label:"5K"},{id:"5",label:"6K"},{id:"6",label:"7K"},{id:"3",label:"8K"}]
    // PushFPS: NVIDIA Image Scaling (SR choice 6) is a single, spatial pass.
    readonly property bool nis: veyra.videoSrQuality === 6
    readonly property int nisSharpness: {
        const v = Number((veyra.preferences || {}).nisSharpness)
        return isFinite(v) && v >= 0 && v <= 100 ? Math.round(v) : 50
    }
    VRow {
        visible: !editor.deblur
        label: qsTr("目标尺寸")
        hint: qsTr("基础超分的尺寸；设置缩回时为中间尺寸。")
        VSeg { objectName: editor.namePrefix+"-sr-target"; options: editor.targets; current: String(veyra.srTargetIndex); onPicked: id => veyra.srTargetIndex=Number(id) }
    }
    VRow {
        visible: veyra.videoSrQuality === 5 || editor.fsrSecond
        enabled: Support.available(veyra, "sr5")
        label: qsTr("FSR 超分版本")
        value: veyra.fsrSrProviderText || ""
        hint: veyra.fsrSrVersion === 2 && !Support.available(veyra, "sr5ml") ? qsTr("需要 AMD RX 9000") :
              veyra.fsrSrVersion === 2 && (veyra.fsrSrProviderText || "").startsWith("3.") ? qsTr("FSR 4 不可用，已回退到 FSR 3.1") :
              (veyra.fsrSrProviderText || "").endsWith("*") ? qsTr("* 组件未返回运行版本，显示加载时选择的版本") : ""
        VSeg {
            objectName: editor.namePrefix + "-fsr-sr-version"
            options: [{id:"0",label:qsTr("自动")},{id:"1",label:"FSR 3.1"}].concat(
                Support.available(veyra,"sr5ml") ? [{id:"2",label:"FSR 4"}] : [])
            current: String(veyra.fsrSrVersion || 0)
            onPicked: id => veyra.fsrSrVersion = Number(id)
        }
    }
    VRow {
        visible: editor.finalFsr
        enabled: Support.available(veyra, "sr5")
        label: qsTr("画面锐化（FSR 内置）")
        value: "RCAS " + veyra.fsrSrSharpness + "%"
        VSlider {
            objectName: editor.namePrefix + "-fsr-sr-sharpness"
            implicitWidth: 150
            from: 0; to: 100; stepSize: 1; live: false; valueFromModel: true
            value: veyra.fsrSrSharpness
            onMoved: v => veyra.fsrSrSharpness = Math.round(v)
        }
    }
    VRow {
        objectName: editor.namePrefix + "-vsr-strength-row"
        visible: (editor.deblur || editor.smartSrSupported || (veyra.dualSrEnabled && veyra.srAlgorithmOf(veyra.dualSrQuality)==="rtx")) && Support.available(veyra, "sr12")
        label: qsTr("VSR 强度")
        value: veyra.vsrStrength + "%"
        VSlider {
            objectName: editor.namePrefix + "-vsr-strength"
            implicitWidth: 150
            from: 0; to: 100; stepSize: 1
            value: veyra.vsrStrength
            onMoved: v => veyra.vsrStrength = Math.round(v)
        }
    }
    VRow {
        objectName: editor.namePrefix + "-nis-sharpness-row"
        visible: editor.nis
        label: qsTr("NIS 锐化")
        help: qsTr("NVIDIA Image Scaling 是一个开源的放大和锐化滤镜，任何品牌的显卡都能用。锐化太高会在边缘出现白边")
        hint: qsTr("0 只放大不锐化；50 为 NVIDIA 默认。一次最多放大 2 倍，更大的倍数由普通缩放补足。")
        value: editor.nisSharpness + "%"
        VSlider {
            objectName: editor.namePrefix + "-nis-sharpness"
            implicitWidth: 150
            from: 0; to: 100; stepSize: 1
            valueFromModel: true
            value: editor.nisSharpness
            resettable: true; defaultValue: 50
            live: false
            onMoved: v => veyra.setPreference("nisSharpness", Math.round(Math.max(0, Math.min(100, v))))
        }
    }
    VRow {
        label: qsTr("超分运动来源")
        hint: qsTr("零运动会限制时序重建；RTX 视频超分不使用此输入")
        VSeg { options:[{id:"0",label:qsTr("零运动")},{id:"1",label:qsTr("光流")}]; current:String(veyra.srMotionSource); onPicked:id=>veyra.srMotionSource=Number(id) }
    }
    VRow {
        label: qsTr("档位")
        hint: qsTr("越高越清晰、越耗时；流媒体只有中和超高两档。")
        enabled: editor.supported; opacity: enabled ? 1 : 0.4
        VSeg {
            objectName: editor.namePrefix+"-sr-quality"
            options: veyra.srTierChoices(veyra.videoSrQuality)
            current: String(veyra.srTierOf(veyra.videoSrQuality))
            onPicked: id => veyra.videoSrQuality = veyra.srQualityFor(veyra.srAlgorithmOf(veyra.videoSrQuality), Number(id))
        }
    }
    // Supersampling: a single RTX Video SR pass at the target, shrunk into this size.
    VRow {
        visible: !editor.deblur
        label: qsTr("超分后缩回到")
        hint: !editor.supported ? qsTr("超分后缩回目前使用 RTX 视频超分")
            : veyra.dualSrEnabled ? qsTr("双重超分开启时不使用；关闭双重超分后恢复。")
            : qsTr("超采样：先超到目标尺寸再精确缩回，更自然、略软；显存更高，降噪和补帧按缩回后尺寸运行。")
        enabled: editor.supported && !veyra.dualSrEnabled
        opacity: enabled ? 1 : 0.4
        VSelect {
            objectName: editor.namePrefix+"-sr-output"
            options: [{id:"0",label:qsTr("不缩回")},{id:"1",label:qsTr("片源尺寸")},{id:"2",label:"2K"},{id:"3",label:"4K"},{id:"4",label:"5K"},{id:"5",label:"6K"},{id:"6",label:"7K"}]
            value: options.find(o=>o.id===String(veyra.srOutput))?.label||qsTr("不缩回")
            onPicked: id => veyra.srOutput=Number(id)
        }
    }
    // Smart SR: detect a source's render extent (console 4K output of a 1080p/1440p game),
    // invert that upscale and let the standard RTX Video SR enlarge the render instead.
    VRow {
        visible: !editor.deblur
        label: qsTr("智能超分")
        hint: !editor.smartSrSupported ? qsTr("智能超分目前仅支持 RTX 视频超分（标准）")
            : veyra.dualSrEnabled || veyra.srOutput !== 0 ? qsTr("双重超分或超分后缩回开启时不使用。")
            : qsTr("游戏机常把 1080p、1440p 的画面放大成 4K 输出。开启后自动检测实际渲染分辨率，精确还原后再超分；原生画面照常处理。用于实时视频，支持 SDR 与 HDR10。列表模式的抗锯齿会移到超分之后执行。")
        enabled: editor.smartSrSupported && !veyra.dualSrEnabled && veyra.srOutput === 0
        opacity: enabled ? 1 : 0.4
        VSwitch { objectName: editor.namePrefix+"-smart-sr-toggle"; checked: veyra.smartSr; onToggled: checked => veyra.smartSr=checked }
    }
    Text { text: veyra.smartSrStatus; visible: !editor.deblur && text.length>0 && veyra.smartSr; color: Theme.t2; font.pixelSize: 11; wrapMode: Text.WordWrap; Layout.fillWidth: true }
    VRow {
        visible: !editor.deblur
        label: qsTr("双重超分")
        hint: editor.nis ? qsTr("NVIDIA Image Scaling 只能单次超分")
                         : qsTr("先完成基础超分，再将结果降低分辨率并执行第二次超分；两次执行独立，会增加耗时和显存。")
        enabled: editor.srAvailable && !editor.nis
        opacity: enabled ? 1 : 0.4
        VSwitch { objectName: editor.namePrefix+"-dual-sr-toggle"; checked: veyra.dualSrEnabled; onToggled: checked => veyra.dualSrEnabled=checked }
    }
    ColumnLayout {
        objectName: editor.namePrefix+"-dual-sr-panel"
        visible: !editor.deblur && veyra.dualSrEnabled
        enabled: editor.srAvailable
        Layout.fillWidth: true
        spacing: 6
        VRow {
            label: qsTr("再次降低到")
            hint: qsTr("降低的是基础超分后的画面，不是原始输入；选项必须小于基础结果和第二次超分目标。")
            VSelect {
                objectName: editor.namePrefix+"-sr-prescale"
                options: [{id:"1",label:"720p"},{id:"2",label:"900p"},{id:"3",label:"1080p"},{id:"4",label:"1440p"},{id:"manual",label:qsTr("手动")}]
                value: editor.manual ? qsTr("手动") : (options.find(o=>o.id===String(veyra.srPrescale))?.label||"1080p")
                onPicked: id => veyra.srPrescale=id==="manual"?175:Number(id)
            }
        }
        VRow {
            visible: editor.manual
            label: qsTr("二次处理比例")
            value: Math.round(percent.displayedValue)+"%"
            VSlider {
                id: percent; objectName: editor.namePrefix+"-sr-prescale-percent"
                valueFromModel: true; from: 50; to: 90; stepSize: 5; live: false
                value: editor.manual?veyra.srPrescale-100:75
                onMoved: value => veyra.srPrescale=100+Math.round(value)
            }
        }
        VRow {
            label: qsTr("第二次超分到")
            VSeg { objectName: editor.namePrefix+"-dual-sr-target"; options: editor.targets; current: String(veyra.dualSrTargetIndex); onPicked: id=>veyra.dualSrTargetIndex=Number(id) }
        }
        VRow {
            label: qsTr("第二次超分算法")
            hint: qsTr("独立于基础超分，可以选任意一种超分；DLSS SR 两次共用上面的 DLSS 模型。")
            VSelect {
                objectName: editor.namePrefix+"-dual-sr-algorithm"
                implicitWidth: 210
                // NVIDIA Image Scaling runs as a single pass only.
                options: (veyra.srBackendChoices || []).filter(o => o.id !== "6" && o.id !== "rtx-db")
                value: options.find(o => o.id === veyra.srAlgorithmOf(veyra.dualSrQuality))?.label || ""
                // Switching between RTX families keeps the tier; DLSS SR and FSR have none.
                onPicked: id => veyra.dualSrQuality = veyra.srQualityFor(id, veyra.srTierOf(veyra.dualSrQuality))
            }
        }
        VRow {
            visible: editor.secondRtx
            label: qsTr("第二次超分档位")
            VSeg {
                objectName: editor.namePrefix+"-dual-sr-quality"
                options: veyra.srTierChoices(veyra.dualSrQuality)
                current: String(veyra.srTierOf(veyra.dualSrQuality))
                onPicked: id => veyra.dualSrQuality = veyra.srQualityFor(veyra.srAlgorithmOf(veyra.dualSrQuality), Number(id))
            }
        }
    }
    // Running sizes of double SR or supersampling, and why a choice did not apply.
    Text { text: veyra.srStageSummary; visible:text.length>0; color: Theme.t2; font.family: Theme.fontUi; font.pixelSize:11; wrapMode:Text.WordWrap; Layout.fillWidth:true }
    Text { text: veyra.srStageNote; visible:text.length>0; color:Theme.t2; font.pixelSize:11; wrapMode:Text.WordWrap; Layout.fillWidth:true }
}
