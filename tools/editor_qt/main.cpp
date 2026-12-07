#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <filesystem>
#include <memory>
#include <QApplication>
#include <QMenu>
#include <QFileInfo>
#include <QFile>
#include <QStyle>
#include <QKeySequence>
#include <functional>
#include <QMainWindow>
#include <QDockWidget>
#include <QTreeWidget>
#include <QPlainTextEdit>
#include <QLabel>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QMessageBox>
#include <QFileDialog>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSet>
#include <QUuid>
#include <QCloseEvent>
#include "XWe/DX/DX12/DX12RaytracingApi.hpp"

using Microsoft::WRL::ComPtr;

namespace {
struct DxrStartup {
    ComPtr<ID3D12Device> device;
    std::unique_ptr<XWe::DX::DX12::DX12RaytracingApi> api;
    QString report;
    bool pipelineReady = false;
};
DxrStartup InitializeDxr() {
    DxrStartup out;
    HRESULT hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&out.device));
    if (FAILED(hr)) { out.report = QString("D3D12 device creation failed: 0x%1").arg((quint32)hr, 8, 16, QChar('0')); return out; }
    D3D12_FEATURE_DATA_D3D12_OPTIONS5 opts{};
    hr = out.device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &opts, sizeof(opts));
    if (FAILED(hr) || opts.RaytracingTier == D3D12_RAYTRACING_TIER_NOT_SUPPORTED) {
        out.report = "DXR unsupported by GPU/driver (OPTIONS5 check)"; return out;
    }
    out.api = std::make_unique<XWe::DX::DX12::DX12RaytracingApi>();
    hr = out.api->Initialize(out.device.Get());
    if (FAILED(hr)) { out.report = QString("DXR interface init failed: 0x%1").arg((quint32)hr, 8, 16, QChar('0')); return out; }
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const auto dxil = std::filesystem::path(exe).parent_path() / L"shaders" / L"pathtrace.dxil";
    hr = out.api->CreatePipeline(dxil.wstring(), 1);
    if (FAILED(hr)) {
        out.report = QString("DXR supported but state object creation failed: HRESULT 0x%1\nDXIL: %2")
            .arg((quint32)hr, 8, 16, QChar('0')).arg(QString::fromStdWString(dxil.wstring()));
        return out;
    }
    out.pipelineReady = true;
    out.report = "DXR state object initialized. Scene dispatch and viewport presentation are not wired yet.";
    return out;
}

QDockWidget* AddDock(QMainWindow* w, const QString& title, QWidget* child, Qt::DockWidgetArea area) {
    auto* d = new QDockWidget(title, w);
    d->setObjectName(title); d->setWidget(child);
    d->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    w->addDockWidget(area, d); return d;
}

QJsonObject NewObject(const QString& name, const QString& type) {
    QJsonObject obj;
    obj["id"] = QUuid::createUuid().toString(QUuid::WithoutBraces);
    obj["name"] = name; obj["type"] = type;
    obj["position"] = QJsonArray{0.0, 0.0, 0.0};
    obj["rotation"] = QJsonArray{0.0, 0.0, 0.0};
    obj["scale"] = QJsonArray{1.0, 1.0, 1.0};
    obj["mesh"] = "";
    obj["material"] = QJsonObject{{"base_color", "#ffffff"}, {"metallic", 0.0}, {"roughness", 1.0}, {"texture", ""}};
    return obj;
}

class Editor final : public QMainWindow {
public:
    Editor() {
        setWindowTitle("FX3.DX12 — Qt Editor 0.5.1");
        resize(1500, 940);
        BuildUi();
        NewScene();
        const auto dxr = InitializeDxr();
        Log(dxr.report);
        statusBar()->showMessage(dxr.pipelineReady ? "DXR state object ready (viewport dispatch pending)" : "DXR initialization failed — see Output Log");
        if (!dxr.pipelineReady) QMessageBox::warning(this, "DXR diagnostic", dxr.report);
    }

protected:
    void closeEvent(QCloseEvent* event) override {
        if (ConfirmDiscard()) event->accept(); else event->ignore();
    }

private:
    QTreeWidget* outliner_{};
    QPlainTextEdit* log_{};
    QWidget* viewport_{};
    QLineEdit* nameEdit_{};
    QLabel* typeLabel_{};
    QDoubleSpinBox* transform_[3][3]{};
    QJsonArray objects_;
    QString filePath_;
    bool dirty_ = false;
    bool updating_ = false;

    void BuildUi() {
        auto* fileMenu = menuBar()->addMenu("&File");
        AddAction(fileMenu, "New", QKeySequence::New, [this]{ if (ConfirmDiscard()) NewScene(); });
        AddAction(fileMenu, "Open...", QKeySequence::Open, [this]{ OpenScene(); });
        AddAction(fileMenu, "Save", QKeySequence::Save, [this]{ SaveScene(false); });
        AddAction(fileMenu, "Save As...", QKeySequence::SaveAs, [this]{ SaveScene(true); });
        fileMenu->addSeparator();
        AddAction(fileMenu, "Exit", QKeySequence::Quit, [this]{ close(); });

        auto* actorMenu = menuBar()->addMenu("&Actor");
        AddAction(actorMenu, "Add Mesh", {}, [this]{ AddActor("Mesh", "mesh"); });
        AddAction(actorMenu, "Add Camera", {}, [this]{ AddActor("Camera", "camera"); });
        AddAction(actorMenu, "Add Directional Light", {}, [this]{ AddActor("Directional Light", "directional_light"); });
        AddAction(actorMenu, "Delete Selected", QKeySequence::Delete, [this]{ DeleteSelected(); });

        auto* toolbar = addToolBar("Main");
        toolbar->addAction("New", this, [this]{ if (ConfirmDiscard()) NewScene(); });
        toolbar->addAction("Open", this, [this]{ OpenScene(); });
        toolbar->addAction("Save", this, [this]{ SaveScene(false); });
        toolbar->addSeparator();
        toolbar->addAction("Add Mesh", this, [this]{ AddActor("Mesh", "mesh"); });
        toolbar->addAction("Delete", this, [this]{ DeleteSelected(); });
        toolbar->addSeparator();
        toolbar->addAction("Play", this, [this]{ Log("Play preview is not connected to runtime yet."); });

        outliner_ = new QTreeWidget; outliner_->setHeaderLabel("World Outliner");
        AddDock(this, "World Outliner", outliner_, Qt::LeftDockWidgetArea);
        connect(outliner_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem*, QTreeWidgetItem*) { LoadDetails(); });

        auto* inspector = new QWidget;
        auto* form = new QFormLayout(inspector);
        nameEdit_ = new QLineEdit;
        typeLabel_ = new QLabel("—");
        form->addRow("Name", nameEdit_); form->addRow("Type", typeLabel_);
        const QString labels[3] = {"X", "Y", "Z"};
        const QString groups[3] = {"Location", "Rotation", "Scale"};
        for (int g=0; g<3; ++g) {
            for (int axis=0; axis<3; ++axis) {
                auto* spin = new QDoubleSpinBox;
                spin->setRange(g==2 ? 0.001 : -100000.0, 100000.0);
                spin->setDecimals(3); spin->setSingleStep(g==1 ? 5.0 : 0.1);
                transform_[g][axis] = spin;
                form->addRow(groups[g] + " " + labels[axis], spin);
                connect(spin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double){ CommitDetails(); });
            }
        }
        connect(nameEdit_, &QLineEdit::textEdited, this, [this]{ CommitDetails(); });
        AddDock(this, "Details", inspector, Qt::RightDockWidgetArea);

        viewport_ = new QLabel("FX3 DX12 VIEWPORT\n\nScene editing is enabled.\nDXR dispatch + swapchain presentation remain pending.");
        static_cast<QLabel*>(viewport_)->setAlignment(Qt::AlignCenter);
        static_cast<QLabel*>(viewport_)->setStyleSheet("background:#17181b;color:#858a94;font-size:18px;");
        setCentralWidget(viewport_);

        log_ = new QPlainTextEdit; log_->setReadOnly(true);
        AddDock(this, "Output Log", log_, Qt::BottomDockWidgetArea);
        setStyleSheet("QMainWindow,QWidget{background:#202124;color:#ddd;} QDockWidget{background:#252629;color:#ddd;} QDockWidget::title{background:#303136;padding:6px;} QTreeWidget,QPlainTextEdit,QLineEdit,QDoubleSpinBox{background:#191a1c;border:1px solid #111;padding:3px;} QToolBar{background:#303136;border:0;spacing:8px;} QStatusBar{background:#191a1c;} QMenuBar,QMenu{background:#303136;color:#ddd;}");
    }

    void AddAction(QMenu* menu, const QString& title, const QKeySequence& shortcut, std::function<void()> fn) {
        auto* action = menu->addAction(title);
        if (!shortcut.isEmpty()) action->setShortcut(shortcut);
        connect(action, &QAction::triggered, this, [fn=std::move(fn)]{ fn(); });
    }

    void NewScene() {
        objects_ = QJsonArray{NewObject("Main Camera", "camera"), NewObject("Sample Mesh", "mesh"), NewObject("Key Light", "directional_light")};
        filePath_.clear(); dirty_ = false; RebuildOutliner(); UpdateTitle();
        Log("Created new scene document.");
    }

    void AddActor(const QString& name, const QString& type) {
        objects_.append(NewObject(name, type)); dirty_ = true; RebuildOutliner();
        outliner_->setCurrentItem(outliner_->topLevelItem(outliner_->topLevelItemCount()-1));
        Log("Added actor: " + name); UpdateTitle();
    }

    void DeleteSelected() {
        auto* item = outliner_->currentItem();
        if (!item) return;
        const QString id = item->data(0, Qt::UserRole).toString();
        QJsonArray next;
        for (const auto value : objects_) if (value.toObject()["id"].toString() != id) next.append(value);
        objects_ = next; dirty_ = true; RebuildOutliner(); LoadDetails(); UpdateTitle();
        Log("Deleted selected actor.");
    }

    void RebuildOutliner() {
        updating_ = true; outliner_->clear();
        for (const auto value : objects_) {
            const auto obj = value.toObject();
            auto* item = new QTreeWidgetItem({obj["name"].toString()});
            item->setData(0, Qt::UserRole, obj["id"].toString());
            item->setIcon(0, style()->standardIcon(QStyle::SP_FileIcon));
            outliner_->addTopLevelItem(item);
        }
        if (outliner_->topLevelItemCount()) outliner_->setCurrentItem(outliner_->topLevelItem(0));
        updating_ = false; LoadDetails();
    }

    int SelectedIndex() const {
        const auto* item = outliner_->currentItem(); if (!item) return -1;
        const QString id = item->data(0, Qt::UserRole).toString();
        for (int i=0; i<objects_.size(); ++i) if (objects_[i].toObject()["id"].toString() == id) return i;
        return -1;
    }

    void LoadDetails() {
        if (updating_) return;
        const int idx = SelectedIndex(); updating_ = true;
        const bool valid = idx >= 0;
        nameEdit_->setEnabled(valid); typeLabel_->setText(valid ? objects_[idx].toObject()["type"].toString() : "—");
        for (auto* spin : {transform_[0][0],transform_[0][1],transform_[0][2],transform_[1][0],transform_[1][1],transform_[1][2],transform_[2][0],transform_[2][1],transform_[2][2]}) spin->setEnabled(valid);
        if (valid) {
            const auto obj = objects_[idx].toObject(); nameEdit_->setText(obj["name"].toString());
            const QJsonArray vectors[3] = {obj["position"].toArray(), obj["rotation"].toArray(), obj["scale"].toArray()};
            for (int g=0; g<3; ++g) for (int a=0; a<3; ++a) transform_[g][a]->setValue(vectors[g].value(a).toDouble(g==2 ? 1.0 : 0.0));
        } else nameEdit_->clear();
        updating_ = false;
    }

    void CommitDetails() {
        if (updating_) return;
        const int idx = SelectedIndex(); if (idx < 0) return;
        QJsonObject obj = objects_[idx].toObject();
        obj["name"] = nameEdit_->text().trimmed().isEmpty() ? "Actor" : nameEdit_->text().trimmed();
        const QString keys[3] = {"position","rotation","scale"};
        for (int g=0; g<3; ++g) {
            QJsonArray vec; for (int a=0; a<3; ++a) vec.append(transform_[g][a]->value());
            obj[keys[g]] = vec;
        }
        objects_[idx] = obj;
        outliner_->currentItem()->setText(0, obj["name"].toString());
        dirty_ = true; UpdateTitle();
    }

    bool ConfirmDiscard() {
        if (!dirty_) return true;
        const auto answer = QMessageBox::question(this, "Unsaved scene", "Save changes before continuing?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
        if (answer == QMessageBox::Cancel) return false;
        if (answer == QMessageBox::Save) return SaveScene(false);
        return true;
    }

    bool SaveScene(bool saveAs) {
        if (saveAs || filePath_.isEmpty()) {
            const QString selected = QFileDialog::getSaveFileName(this, "Save Scene", filePath_.isEmpty() ? "Scene.fx3scene" : filePath_, "FX3 Scene (*.fx3scene)");
            if (selected.isEmpty()) return false;
            filePath_ = selected;
        }
        QJsonObject root{{"format","FX3Scene"},{"version",1},{"objects",objects_}};
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly)) { QMessageBox::critical(this,"Save failed",file.errorString()); return false; }
        if (file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) < 0 || !file.commit()) {
            QMessageBox::critical(this,"Save failed",file.errorString()); return false;
        }
        dirty_ = false; UpdateTitle(); Log("Saved scene: " + filePath_); return true;
    }

    void OpenScene() {
        if (!ConfirmDiscard()) return;
        const QString path = QFileDialog::getOpenFileName(this, "Open Scene", {}, "FX3 Scene (*.fx3scene);;JSON (*.json)");
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) { QMessageBox::critical(this,"Open failed",file.errorString()); return; }
        QJsonParseError error{};
        const auto doc = QJsonDocument::fromJson(file.readAll(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject()) { QMessageBox::critical(this,"Invalid scene",error.errorString()); return; }
        const auto root = doc.object();
        if (root["format"].toString() != "FX3Scene" || root["version"].toInt() != 1 || !root["objects"].isArray()) {
            QMessageBox::critical(this,"Invalid scene","Expected FX3Scene version 1 with an objects array."); return;
        }
        const auto incoming = root["objects"].toArray(); QSet<QString> ids;
        for (const auto value : incoming) {
            if (!value.isObject()) { QMessageBox::critical(this,"Invalid scene","Each object must be a JSON object."); return; }
            const auto obj = value.toObject(); const QString id = obj["id"].toString();
            if (id.isEmpty() || ids.contains(id) || obj["name"].toString().isEmpty() || obj["type"].toString().isEmpty()) {
                QMessageBox::critical(this,"Invalid scene","Object ID/name/type is missing or IDs are duplicated."); return;
            }
            ids.insert(id);
            for (const QString key : {"position","rotation","scale"}) {
                const auto vec = obj[key].toArray();
                if (vec.size()!=3 || !vec[0].isDouble() || !vec[1].isDouble() || !vec[2].isDouble()) {
                    QMessageBox::critical(this,"Invalid scene","Transform vectors must contain three numeric values."); return;
                }
            }
        }
        objects_ = incoming; filePath_ = path; dirty_ = false; RebuildOutliner(); UpdateTitle();
        Log("Opened scene: " + filePath_);
    }

    void UpdateTitle() { setWindowTitle(QString("FX3.DX12 — Qt Editor 0.5.1%1%2").arg(dirty_ ? " *" : "").arg(filePath_.isEmpty() ? "" : " — " + QFileInfo(filePath_).fileName())); }
    void Log(const QString& text) { if (log_) log_->appendPlainText(text); }
};
}

int main(int argc, char** argv) {
    QApplication app(argc, argv); app.setApplicationName("FX3.DX12 Editor"); app.setStyle("Fusion");
    Editor editor; editor.show(); return app.exec();
}
