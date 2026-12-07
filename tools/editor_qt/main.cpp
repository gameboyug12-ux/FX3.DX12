#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <filesystem>
#include <memory>
#include <string>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QTreeWidget>
#include <QPlainTextEdit>
#include <QLabel>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QVBoxLayout>
#include <QWidget>
#include <QMessageBox>
#include "XWe/DX/DX12/DX12RaytracingApi.hpp"

using Microsoft::WRL::ComPtr;
namespace {
struct DxrStartup {
    ComPtr<ID3D12Device> device;
    std::unique_ptr<XWe::DX::DX12::DX12RaytracingApi> api;
    QString report;
    bool pipelineReady=false;
};
DxrStartup InitializeDxr() {
    DxrStartup out;
    // DXR 1.0 hardware may expose D3D feature level 11_0; requiring 12_0 here\n    // incorrectly rejects some ray-tracing-capable adapters before OPTIONS5.\n    HRESULT hr=D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&out.device));
    if(FAILED(hr)){out.report=QString("D3D12 device creation failed: 0x%1").arg((quint32)hr,8,16,QChar('0'));return out;}
    D3D12_FEATURE_DATA_D3D12_OPTIONS5 opts{};
    hr=out.device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5,&opts,sizeof(opts));
    if(FAILED(hr)||opts.RaytracingTier==D3D12_RAYTRACING_TIER_NOT_SUPPORTED){out.report="DXR unsupported by GPU/driver (OPTIONS5 check)";return out;}
    out.api=std::make_unique<XWe::DX::DX12::DX12RaytracingApi>();
    hr=out.api->Initialize(out.device.Get());
    if(FAILED(hr)){out.report=QString("DXR device interface init failed: 0x%1").arg((quint32)hr,8,16,QChar('0'));return out;}
    wchar_t exe[MAX_PATH]{};GetModuleFileNameW(nullptr,exe,MAX_PATH);
    auto dxil=std::filesystem::path(exe).parent_path()/L"shaders"/L"pathtrace.dxil";
    hr=out.api->CreatePipeline(dxil.wstring(),1);
    if(FAILED(hr)){
        out.report=QString("DXR is supported, but CreateStateObject/PSO failed: HRESULT 0x%1. DXIL: %2")
            .arg((quint32)hr,8,16,QChar('0')).arg(QString::fromStdWString(dxil.wstring()));
        return out;
    }
    out.pipelineReady=true;
    out.report="DXR supported; raytracing state object successfully created. Viewport dispatch is the next integration stage.";
    return out;
}
QDockWidget* dock(QMainWindow* w,const QString& title,QWidget* child,Qt::DockWidgetArea area){
    auto* d=new QDockWidget(title,w);d->setObjectName(title);d->setWidget(child);d->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable|QDockWidget::DockWidgetClosable);w->addDockWidget(area,d);return d;
}
QWidget* placeholder(const QString& text){
    auto* w=new QWidget;auto* l=new QVBoxLayout(w);auto* label=new QLabel(text);label->setAlignment(Qt::AlignCenter);label->setWordWrap(true);l->addWidget(label);return w;
}
}
int main(int argc,char** argv){
    QApplication app(argc,argv);app.setApplicationName("FX3.DX12 Editor");app.setStyle("Fusion");
    app.setStyleSheet("QMainWindow,QWidget{background:#202124;color:#ddd;} QDockWidget{background:#252629;color:#ddd;} QDockWidget::title{background:#303136;padding:6px;} QTreeWidget,QPlainTextEdit{background:#191a1c;border:1px solid #111;} QToolBar{background:#303136;border:0;spacing:8px;} QStatusBar{background:#191a1c;} QPushButton{background:#3a7ecb;padding:5px;}");
    QMainWindow window;window.setWindowTitle("FX3.DX12 — Qt Editor 0.5.1");window.resize(1500,940);
    auto* outliner=new QTreeWidget;outliner->setHeaderLabel("World");outliner->addTopLevelItems({new QTreeWidgetItem({"DirectionalLight"}),new QTreeWidgetItem({"Camera"}),new QTreeWidgetItem({"Floor"}),new QTreeWidgetItem({"PhysicsSphere_01"}),new QTreeWidgetItem({"PhysicsSphere_02"})});
    dock(&window,"World Outliner",outliner,Qt::LeftDockWidgetArea);
    auto* details=new QPlainTextEdit;details->setReadOnly(true);details->setPlainText("Selected Actor\n\nTransform\n  Location  0, 0, 0\n  Rotation  0, 0, 0\n  Scale     1, 1, 1\n\nComponents\n  Add Component");dock(&window,"Details",details,Qt::RightDockWidgetArea);
    auto* content=new QTreeWidget;content->setHeaderLabel("Content Browser");content->addTopLevelItems({new QTreeWidgetItem({"Engine"}),new QTreeWidgetItem({"Maps"}),new QTreeWidgetItem({"Materials"}),new QTreeWidgetItem({"Meshes"}),new QTreeWidgetItem({"Textures"})});dock(&window,"Content Browser",content,Qt::BottomDockWidgetArea);
    auto* viewport=placeholder("FX3 DX12 VIEWPORT\n\nDXR startup diagnostics run at launch.\nRay dispatch + swapchain presentation will render here.");window.setCentralWidget(viewport);
    auto* toolbar=window.addToolBar("Main");toolbar->addAction("Save");toolbar->addAction("Build");toolbar->addSeparator();toolbar->addAction("Play");toolbar->addAction("Pause");toolbar->addAction("Stop");
    auto* log=new QPlainTextEdit;log->setReadOnly(true);dock(&window,"Output Log",log,Qt::BottomDockWidgetArea);
    auto dxr=InitializeDxr();log->appendPlainText(dxr.report);window.statusBar()->showMessage(dxr.pipelineReady?"DXR state object ready":"DXR/PSO initialization failed — see Output Log");
    if(!dxr.pipelineReady)QMessageBox::warning(&window,"DXR Preview / PSO",dxr.report);
    window.show();return app.exec();
}
