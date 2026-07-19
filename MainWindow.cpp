
#include "include/MainWindow.h"

#include <QApplication>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMenu>
#include <QMessageBox>
#include <QPixmap>
#include <QImage>
#include <QSignalBlocker>

#include <type_traits>
#include <variant>

using RT::Box;
using RT::InvalidMaterialID;
using RT::InvalidObjectID;
using RT::Material;
using RT::MaterialID;
using RT::ObjectID;
using RT::Plane;
using RT::Rigidbody;
using RT::SceneObject;
using RT::Shape;
using RT::Sphere;
using RT::Vec3;

namespace
{
    float f(const QDoubleSpinBox* widget) { return static_cast<float>(widget->value()); }
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Ray Tracer Editor");
    resize(1400, 780);

    m_FinalRenderSettings.Width = 800;
    m_FinalRenderSettings.Height = 600;
    m_FinalRenderSettings.SamplesPerPixel = 4;
    m_FinalRenderSettings.MaxDepth = 5;

    // The live loop trades quality for speed — a CPU ray tracer at full
    // quality can't hit interactive frame rates, so the preview runs at a
    // fraction of the resolution/samples/bounce depth. Same aspect ratio as
    // the final render so nothing looks stretched between the two.
    m_PreviewSettings.Width = 240;
    m_PreviewSettings.Height = 180;
    m_PreviewSettings.SamplesPerPixel = 1;
    m_PreviewSettings.MaxDepth = 2;

    m_Scene.SceneCamera = RT::Camera(
        Vec3(0.0f, 0.0f, -5.0f),
        60.0f,
        static_cast<float>(m_FinalRenderSettings.Width) / static_cast<float>(m_FinalRenderSettings.Height));

    SetupUI();
    RefreshObjectList();
    RefreshMaterialList();

    m_SimulationTimer = new QTimer(this);
    m_SimulationTimer->setInterval(33); // ~30Hz
    connect(m_SimulationTimer, &QTimer::timeout, this, &MainWindow::OnSimulationTick);

    connect(m_ObjectList,   &QListWidget::itemSelectionChanged, this, &MainWindow::OnSelectionChanged);
    connect(m_CameraList,   &QListWidget::itemSelectionChanged, this, &MainWindow::OnSelectionChanged);
    connect(m_LightList,    &QListWidget::itemSelectionChanged, this, &MainWindow::OnSelectionChanged);
    connect(m_MaterialList, &QListWidget::itemSelectionChanged, this, &MainWindow::OnSelectionChanged);

    connect(m_ObjectList,   &QListWidget::itemChanged, this, &MainWindow::OnObjectRenamed);
    connect(m_MaterialList, &QListWidget::itemChanged, this, &MainWindow::OnMaterialRenamed);

    connect(m_ApplyButton,          &QPushButton::clicked, this, &MainWindow::OnApplyProperties);
    connect(m_RenderButton,         &QPushButton::clicked, this, &MainWindow::OnRenderClicked);
    connect(m_PlayPauseButton,      &QPushButton::clicked, this, &MainWindow::OnPlayPauseToggled);
    connect(m_RenderView,           &RenderView::Clicked,  this, &MainWindow::OnRenderViewClicked);
    connect(m_RemoveObjectButton,   &QPushButton::clicked, this, &MainWindow::OnRemoveObject);
    connect(m_AddMaterialButton,    &QPushButton::clicked, this, &MainWindow::OnAddMaterial);
    connect(m_RemoveMaterialButton, &QPushButton::clicked, this, &MainWindow::OnRemoveMaterial);
}

void MainWindow::SetupUI()
{
    m_CentralWidget = new QWidget(this);
    setCentralWidget(m_CentralWidget);

    auto* rootLayout = new QHBoxLayout(m_CentralWidget);

    // --- Left panel: scene hierarchy --------------------------------------
    auto* leftLayout = new QVBoxLayout();

    m_ObjectList   = new QListWidget();
    m_CameraList   = new QListWidget();
    m_LightList    = new QListWidget();
    m_MaterialList = new QListWidget();

    m_ObjectList->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_MaterialList->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);

    m_CameraList->addItem("Main Camera");
    m_LightList->addItem("Point Light");

    auto* objGroup = new QGroupBox("Objects");
    auto* objGroupLayout = new QVBoxLayout();
    objGroupLayout->addWidget(m_ObjectList);

    m_AddObjectButton = new QToolButton();
    m_AddObjectButton->setText("Add");
    m_AddObjectButton->setPopupMode(QToolButton::InstantPopup);

    auto* addObjectMenu = new QMenu(m_AddObjectButton);
    addObjectMenu->addAction("Sphere", this, &MainWindow::OnAddSphere);
    addObjectMenu->addAction("Plane",  this, &MainWindow::OnAddPlane);
    addObjectMenu->addAction("Box",    this, &MainWindow::OnAddBox);
    m_AddObjectButton->setMenu(addObjectMenu);

    m_RemoveObjectButton = new QPushButton("Remove");
    auto* objBtnLayout = new QHBoxLayout();
    objBtnLayout->addWidget(m_AddObjectButton);
    objBtnLayout->addWidget(m_RemoveObjectButton);
    objGroupLayout->addLayout(objBtnLayout);
    objGroup->setLayout(objGroupLayout);

    auto* camGroup = new QGroupBox("Camera");
    camGroup->setLayout(new QVBoxLayout());
    camGroup->layout()->addWidget(m_CameraList);

    auto* lightGroup = new QGroupBox("Lights");
    lightGroup->setLayout(new QVBoxLayout());
    lightGroup->layout()->addWidget(m_LightList);

    auto* matGroup = new QGroupBox("Materials");
    auto* matGroupLayout = new QVBoxLayout();
    matGroupLayout->addWidget(m_MaterialList);

    m_AddMaterialButton    = new QPushButton("Add");
    m_RemoveMaterialButton = new QPushButton("Remove");
    auto* matBtnLayout = new QHBoxLayout();
    matBtnLayout->addWidget(m_AddMaterialButton);
    matBtnLayout->addWidget(m_RemoveMaterialButton);
    matGroupLayout->addLayout(matBtnLayout);
    matGroup->setLayout(matGroupLayout);

    leftLayout->addWidget(objGroup);
    leftLayout->addWidget(camGroup);
    leftLayout->addWidget(lightGroup);
    leftLayout->addWidget(matGroup);
    leftLayout->addStretch();

    auto* leftPanel = new QWidget();
    leftPanel->setLayout(leftLayout);
    leftPanel->setFixedWidth(240);

    // --- Middle panel: viewport ---------------------------------------------
    m_RenderView = new RenderView();
    m_RenderView->setText("Press Play to start the live preview, or Final Render for a still");
    m_RenderView->setAlignment(Qt::AlignCenter);
    // Fixed once, here, and never touched again — RenderFrame() scales
    // whatever resolution it rendered at (preview or final) to fill this,
    // instead of resizing the widget itself.
    m_RenderView->setFixedSize(m_FinalRenderSettings.Width, m_FinalRenderSettings.Height);
    m_RenderView->setStyleSheet("background-color: #202020; color: #aaaaaa;");
    m_RenderView->setCursor(Qt::CrossCursor);

    m_PlayPauseButton = new QPushButton("Play");
    m_RenderButton     = new QPushButton("Final Render");

    auto* viewportButtons = new QHBoxLayout();
    viewportButtons->addWidget(m_PlayPauseButton);
    viewportButtons->addWidget(m_RenderButton);

    auto* hint = new QLabel("Left-click: push an object, or drop a new one onto empty space. Right-click: pick up a static object.");
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #888888;");

    auto* middleLayout = new QVBoxLayout();
    middleLayout->addWidget(m_RenderView, 1);
    middleLayout->addWidget(hint);
    middleLayout->addLayout(viewportButtons);

    auto* middlePanel = new QWidget();
    middlePanel->setLayout(middleLayout);

    // --- Right panel: property inspector -----------------------------------
    m_PosX = new QDoubleSpinBox();  m_PosX->setRange(-1000, 1000);  m_PosX->setDecimals(2);
    m_PosY = new QDoubleSpinBox();  m_PosY->setRange(-1000, 1000);  m_PosY->setDecimals(2);
    m_PosZ = new QDoubleSpinBox();  m_PosZ->setRange(-1000, 1000);  m_PosZ->setDecimals(2);
    m_Radius = new QDoubleSpinBox(); m_Radius->setRange(0.01, 1000); m_Radius->setDecimals(2);
    m_Fov = new QDoubleSpinBox();   m_Fov->setRange(1, 179);        m_Fov->setDecimals(1);

    m_NormalX = new QDoubleSpinBox(); m_NormalX->setRange(-1, 1); m_NormalX->setSingleStep(0.05); m_NormalX->setDecimals(2);
    m_NormalY = new QDoubleSpinBox(); m_NormalY->setRange(-1, 1); m_NormalY->setSingleStep(0.05); m_NormalY->setDecimals(2);
    m_NormalZ = new QDoubleSpinBox(); m_NormalZ->setRange(-1, 1); m_NormalZ->setSingleStep(0.05); m_NormalZ->setDecimals(2);

    m_MaxX = new QDoubleSpinBox(); m_MaxX->setRange(-1000, 1000); m_MaxX->setDecimals(2);
    m_MaxY = new QDoubleSpinBox(); m_MaxY->setRange(-1000, 1000); m_MaxY->setDecimals(2);
    m_MaxZ = new QDoubleSpinBox(); m_MaxZ->setRange(-1000, 1000); m_MaxZ->setDecimals(2);

    m_ColorR = new QDoubleSpinBox(); m_ColorR->setRange(0, 1); m_ColorR->setSingleStep(0.05); m_ColorR->setDecimals(2);
    m_ColorG = new QDoubleSpinBox(); m_ColorG->setRange(0, 1); m_ColorG->setSingleStep(0.05); m_ColorG->setDecimals(2);
    m_ColorB = new QDoubleSpinBox(); m_ColorB->setRange(0, 1); m_ColorB->setSingleStep(0.05); m_ColorB->setDecimals(2);
    m_Reflectivity = new QDoubleSpinBox(); m_Reflectivity->setRange(0, 1); m_Reflectivity->setSingleStep(0.05); m_Reflectivity->setDecimals(2);
    m_Specular     = new QDoubleSpinBox(); m_Specular->setRange(0, 1);     m_Specular->setSingleStep(0.05);     m_Specular->setDecimals(2);
    m_Shininess    = new QDoubleSpinBox(); m_Shininess->setRange(1, 256);  m_Shininess->setDecimals(1);

    m_MaterialCombo = new QComboBox();

    m_PhysicsEnabled = new QCheckBox("Enable Physics");
    m_Mass           = new QDoubleSpinBox(); m_Mass->setRange(0.01, 1000); m_Mass->setDecimals(2);
    m_Restitution    = new QDoubleSpinBox(); m_Restitution->setRange(0, 1); m_Restitution->setSingleStep(0.05); m_Restitution->setDecimals(2);

    m_PropertyLayout = new QFormLayout();
    auto* propertyWidget = new QWidget();
    propertyWidget->setLayout(m_PropertyLayout);

    m_ApplyButton = new QPushButton("Apply");

    auto* rightLayout = new QVBoxLayout();
    rightLayout->addWidget(new QLabel("Properties"));
    rightLayout->addWidget(propertyWidget);
    rightLayout->addStretch();
    rightLayout->addWidget(m_ApplyButton);

    auto* rightPanel = new QWidget();
    rightPanel->setLayout(rightLayout);
    rightPanel->setFixedWidth(260);

    rootLayout->addWidget(leftPanel);
    rootLayout->addWidget(middlePanel, 1);
    rootLayout->addWidget(rightPanel);
}

// --- List <-> Scene sync -------------------------------------------------

void MainWindow::RefreshObjectList()
{
    const QSignalBlocker blocker(m_ObjectList);
    m_ObjectList->clear();
    for (const SceneObject& object : m_Scene.GetObjects())
    {
        auto* item = new QListWidgetItem(QString::fromStdString(object.Name));
        item->setFlags(item->flags() | Qt::ItemIsEditable);
        item->setData(Qt::UserRole, object.Id);
        m_ObjectList->addItem(item);
    }
}

void MainWindow::RefreshMaterialList()
{
    const QSignalBlocker blocker(m_MaterialList);
    m_MaterialList->clear();
    for (const Material& material : m_Scene.GetMaterials())
    {
        auto* item = new QListWidgetItem(QString::fromStdString(material.Name));
        item->setFlags(item->flags() | Qt::ItemIsEditable);
        item->setData(Qt::UserRole, material.Id);
        m_MaterialList->addItem(item);
    }
}

void MainWindow::SelectObjectInList(ObjectID id)
{
    for (int i = 0; i < m_ObjectList->count(); ++i)
    {
        if (m_ObjectList->item(i)->data(Qt::UserRole).toInt() == id)
        {
            m_ObjectList->setCurrentRow(i);
            return;
        }
    }
}

void MainWindow::SelectMaterialInList(MaterialID id)
{
    for (int i = 0; i < m_MaterialList->count(); ++i)
    {
        if (m_MaterialList->item(i)->data(Qt::UserRole).toInt() == id)
        {
            m_MaterialList->setCurrentRow(i);
            return;
        }
    }
}

void MainWindow::OnObjectRenamed(QListWidgetItem* item)
{
    if (!item)
        return;

    const ObjectID id = item->data(Qt::UserRole).toInt();
    SceneObject* object = m_Scene.FindObject(id);
    if (!object)
        return;

    const QString trimmed = item->text().trimmed();
    if (trimmed.isEmpty())
    {
        const QSignalBlocker blocker(m_ObjectList);
        item->setText(QString::fromStdString(object->Name));
        return;
    }

    object->Name = trimmed.toStdString();
}

void MainWindow::OnMaterialRenamed(QListWidgetItem* item)
{
    if (!item)
        return;

    const MaterialID id = item->data(Qt::UserRole).toInt();
    Material* material = m_Scene.FindMaterial(id);
    if (!material)
        return;

    const QString trimmed = item->text().trimmed();
    if (trimmed.isEmpty())
    {
        const QSignalBlocker blocker(m_MaterialList);
        item->setText(QString::fromStdString(material->Name));
        return;
    }

    material->Name = trimmed.toStdString();
}

// --- Selection / property panel -----------------------------------------

void MainWindow::ClearPropertyPanel()
{
    while (m_PropertyLayout->rowCount() > 0)
    {
        // removeRow() would DELETE both widgets in the row — but the field
        // widgets here are reused members shared across every selection
        // kind, not throwaway widgets. takeRow() detaches without deleting;
        // we only dispose of the auto-generated label.
        const QFormLayout::TakeRowResult row = m_PropertyLayout->takeRow(0);

        if (row.labelItem)
        {
            delete row.labelItem->widget();
            delete row.labelItem;
        }
        if (row.fieldItem)
        {
            if (QWidget* fieldWidget = row.fieldItem->widget())
                fieldWidget->hide();
            delete row.fieldItem;
        }
    }

    m_SelectionKind = SelectionKind::None;
    m_SelectedObjectId = InvalidObjectID;
    m_SelectedMaterialId = InvalidMaterialID;
}

void MainWindow::OnSelectionChanged()
{
    ClearPropertyPanel();

    if (!m_ObjectList->selectedItems().isEmpty())
    {
        m_SelectionKind = SelectionKind::Object;
        m_SelectedObjectId = m_ObjectList->currentItem()->data(Qt::UserRole).toInt();
        ShowObjectProperties(m_SelectedObjectId);
    }
    else if (!m_CameraList->selectedItems().isEmpty())
    {
        m_SelectionKind = SelectionKind::Camera;
        ShowCameraProperties();
    }
    else if (!m_LightList->selectedItems().isEmpty())
    {
        m_SelectionKind = SelectionKind::Light;
        ShowLightProperties();
    }
    else if (!m_MaterialList->selectedItems().isEmpty())
    {
        m_SelectionKind = SelectionKind::Material;
        m_SelectedMaterialId = m_MaterialList->currentItem()->data(Qt::UserRole).toInt();
        ShowMaterialProperties(m_SelectedMaterialId);
    }
}

void MainWindow::AddPropertyRow(const QString& label, QWidget* widget)
{
    widget->show();
    m_PropertyLayout->addRow(label, widget);
}

void MainWindow::ShowObjectProperties(ObjectID id)
{
    SceneObject* object = m_Scene.FindObject(id);
    if (!object)
        return;

    const bool isPlane = std::holds_alternative<Plane>(object->Geometry);

    std::visit([this](auto&& shape)
    {
        using T = std::decay_t<decltype(shape)>;
        if constexpr (std::is_same_v<T, Sphere>)
        {
            m_PosX->setValue(shape.Center.x);
            m_PosY->setValue(shape.Center.y);
            m_PosZ->setValue(shape.Center.z);
            m_Radius->setValue(shape.Radius);
            AddPropertyRow("Center X:", m_PosX);
            AddPropertyRow("Center Y:", m_PosY);
            AddPropertyRow("Center Z:", m_PosZ);
            AddPropertyRow("Radius:", m_Radius);
        }
        else if constexpr (std::is_same_v<T, Plane>)
        {
            m_PosX->setValue(shape.Point.x);
            m_PosY->setValue(shape.Point.y);
            m_PosZ->setValue(shape.Point.z);
            m_NormalX->setValue(shape.Normal.x);
            m_NormalY->setValue(shape.Normal.y);
            m_NormalZ->setValue(shape.Normal.z);
            AddPropertyRow("Point X:", m_PosX);
            AddPropertyRow("Point Y:", m_PosY);
            AddPropertyRow("Point Z:", m_PosZ);
            AddPropertyRow("Normal X:", m_NormalX);
            AddPropertyRow("Normal Y:", m_NormalY);
            AddPropertyRow("Normal Z:", m_NormalZ);
        }
        else // Box
        {
            m_PosX->setValue(shape.Min.x);
            m_PosY->setValue(shape.Min.y);
            m_PosZ->setValue(shape.Min.z);
            m_MaxX->setValue(shape.Max.x);
            m_MaxY->setValue(shape.Max.y);
            m_MaxZ->setValue(shape.Max.z);
            AddPropertyRow("Min X:", m_PosX);
            AddPropertyRow("Min Y:", m_PosY);
            AddPropertyRow("Min Z:", m_PosZ);
            AddPropertyRow("Max X:", m_MaxX);
            AddPropertyRow("Max Y:", m_MaxY);
            AddPropertyRow("Max Z:", m_MaxZ);
        }
    }, object->Geometry);

    m_MaterialCombo->clear();
    int currentRow = 0;
    int row = 0;
    for (const Material& material : m_Scene.GetMaterials())
    {
        m_MaterialCombo->addItem(QString::fromStdString(material.Name), material.Id);
        if (material.Id == object->MaterialId)
            currentRow = row;
        ++row;
    }
    m_MaterialCombo->setCurrentIndex(currentRow);
    AddPropertyRow("Material:", m_MaterialCombo);

    // Planes are always static ground/walls in this engine — no rotation,
    // no Rigidbody. Only Sphere and Box can become dynamic.
    if (!isPlane)
    {
        m_PhysicsEnabled->setChecked(object->Body.has_value());
        m_Mass->setValue(object->Body ? object->Body->Mass : 1.0f);
        m_Restitution->setValue(object->Body ? object->Body->Restitution : 0.4f);
        AddPropertyRow("", m_PhysicsEnabled);
        AddPropertyRow("Mass:", m_Mass);
        AddPropertyRow("Restitution:", m_Restitution);
    }
}

void MainWindow::ShowCameraProperties()
{
    const Vec3& pos = m_Scene.SceneCamera.GetPosition();
    m_PosX->setValue(pos.x);
    m_PosY->setValue(pos.y);
    m_PosZ->setValue(pos.z);
    m_Fov->setValue(m_Scene.SceneCamera.GetFovDegrees());

    AddPropertyRow("Position X:", m_PosX);
    AddPropertyRow("Position Y:", m_PosY);
    AddPropertyRow("Position Z:", m_PosZ);
    AddPropertyRow("FOV (deg):", m_Fov);
}

void MainWindow::ShowLightProperties()
{
    m_PosX->setValue(m_Scene.LightPosition.x);
    m_PosY->setValue(m_Scene.LightPosition.y);
    m_PosZ->setValue(m_Scene.LightPosition.z);

    AddPropertyRow("Position X:", m_PosX);
    AddPropertyRow("Position Y:", m_PosY);
    AddPropertyRow("Position Z:", m_PosZ);
}

void MainWindow::ShowMaterialProperties(MaterialID id)
{
    Material* material = m_Scene.FindMaterial(id);
    if (!material)
        return;

    m_ColorR->setValue(material->Color.x);
    m_ColorG->setValue(material->Color.y);
    m_ColorB->setValue(material->Color.z);
    m_Reflectivity->setValue(material->Reflectivity);
    m_Specular->setValue(material->Specular);
    m_Shininess->setValue(material->Shininess);

    AddPropertyRow("Color R:", m_ColorR);
    AddPropertyRow("Color G:", m_ColorG);
    AddPropertyRow("Color B:", m_ColorB);
    AddPropertyRow("Reflectivity:", m_Reflectivity);
    AddPropertyRow("Specular:", m_Specular);
    AddPropertyRow("Shininess:", m_Shininess);
}

void MainWindow::OnApplyProperties()
{
    switch (m_SelectionKind)
    {
        case SelectionKind::Object:
            if (SceneObject* object = m_Scene.FindObject(m_SelectedObjectId))
            {
                std::visit([this](auto&& shape)
                {
                    using T = std::decay_t<decltype(shape)>;
                    if constexpr (std::is_same_v<T, Sphere>)
                    {
                        shape.Center = Vec3(f(m_PosX), f(m_PosY), f(m_PosZ));
                        shape.Radius = f(m_Radius);
                    }
                    else if constexpr (std::is_same_v<T, Plane>)
                    {
                        shape.Point  = Vec3(f(m_PosX), f(m_PosY), f(m_PosZ));
                        shape.Normal = Vec3(f(m_NormalX), f(m_NormalY), f(m_NormalZ)).Normalized();
                    }
                    else // Box
                    {
                        shape.Min = Vec3(f(m_PosX), f(m_PosY), f(m_PosZ));
                        shape.Max = Vec3(f(m_MaxX), f(m_MaxY), f(m_MaxZ));
                    }
                }, object->Geometry);
                object->MaterialId = m_MaterialCombo->currentData().toInt();

                if (!std::holds_alternative<Plane>(object->Geometry))
                {
                    if (m_PhysicsEnabled->isChecked())
                    {
                        if (!object->Body)
                            object->Body = Rigidbody{};
                        object->Body->Mass        = f(m_Mass);
                        object->Body->Restitution = f(m_Restitution);
                    }
                    else
                    {
                        object->Body.reset();
                    }
                }
            }
            break;

        case SelectionKind::Camera:
            m_Scene.SceneCamera.SetPosition(Vec3(f(m_PosX), f(m_PosY), f(m_PosZ)));
            m_Scene.SceneCamera.SetFov(f(m_Fov));
            break;

        case SelectionKind::Light:
            m_Scene.LightPosition = Vec3(f(m_PosX), f(m_PosY), f(m_PosZ));
            break;

        case SelectionKind::Material:
            if (Material* material = m_Scene.FindMaterial(m_SelectedMaterialId))
            {
                material->Color = Vec3(f(m_ColorR), f(m_ColorG), f(m_ColorB));
                material->Reflectivity = f(m_Reflectivity);
                material->Specular     = f(m_Specular);
                material->Shininess    = f(m_Shininess);
            }
            break;

        case SelectionKind::None:
            break;
    }

    if (!m_SimulationTimer->isActive())
        RenderFrame(m_PreviewSettings);
}

// --- Add / Remove ---------------------------------------------------------

void MainWindow::AddObjectAndSelect(Shape shape)
{
    if (m_Scene.GetMaterials().empty())
        return;

    const float offset = static_cast<float>(m_Scene.GetObjects().size()) * 1.5f;
    const MaterialID defaultMaterial = m_Scene.GetMaterials().front().Id;

    std::visit([offset](auto&& s)
    {
        using T = std::decay_t<decltype(s)>;
        if constexpr (std::is_same_v<T, Sphere>)
        {
            s.Center = Vec3(offset, 0.0f, 0.0f);
        }
        else if constexpr (std::is_same_v<T, Plane>)
        {
            s.Point = Vec3(0.0f, -1.0f, 0.0f);
        }
        else // Box
        {
            s.Min = Vec3(offset - 0.5f, -0.5f, -0.5f);
            s.Max = Vec3(offset + 0.5f,  0.5f,  0.5f);
        }
    }, shape);

    const ObjectID id = m_Scene.AddObject(std::move(shape), defaultMaterial);
    RefreshObjectList();
    SelectObjectInList(id);
}

void MainWindow::OnAddSphere() { AddObjectAndSelect(Sphere{ Vec3(), 1.0f }); }
void MainWindow::OnAddPlane()  { AddObjectAndSelect(Plane{ Vec3(), Vec3(0.0f, 1.0f, 0.0f) }); }
void MainWindow::OnAddBox()    { AddObjectAndSelect(Box{ Vec3(-0.5f, -0.5f, -0.5f), Vec3(0.5f, 0.5f, 0.5f) }); }

void MainWindow::OnRemoveObject()
{
    if (m_SelectionKind != SelectionKind::Object || m_SelectedObjectId == InvalidObjectID)
    {
        QMessageBox::information(this, "No Selection", "Select an object to remove.");
        return;
    }

    m_Scene.RemoveObject(m_SelectedObjectId);
    RefreshObjectList();
    ClearPropertyPanel();
}

void MainWindow::OnAddMaterial()
{
    const MaterialID id = m_Scene.AddMaterial(Material{});
    RefreshMaterialList();
    SelectMaterialInList(id);
}

void MainWindow::OnRemoveMaterial()
{
    if (m_SelectionKind != SelectionKind::Material || m_SelectedMaterialId == InvalidMaterialID)
    {
        QMessageBox::information(this, "No Selection", "Select a material to remove.");
        return;
    }

    if (m_Scene.GetMaterials().size() <= 1)
    {
        QMessageBox::warning(this, "Cannot Remove", "At least one material must remain.");
        return;
    }

    m_Scene.RemoveMaterial(m_SelectedMaterialId);
    RefreshMaterialList();
    ClearPropertyPanel();
}

// --- Rendering & simulation loop ------------------------------------------

void MainWindow::RenderFrame(const RT::RenderSettings& settings)
{
    const RT::Renderer renderer;
    const std::vector<std::uint8_t> pixels = renderer.Render(m_Scene, settings);

    const QImage image(pixels.data(), settings.Width, settings.Height, QImage::Format_RGB888);

    // The widget's on-screen size is fixed once in SetupUI() and never
    // changes — only the underlying pixel resolution varies (low-res
    // preview vs high-res final render). Scale the pixmap up/down to fill
    // that fixed size instead of resizing the widget itself, which is what
    // was causing the viewport to visibly shrink and grow between renders.
    const QPixmap scaled = QPixmap::fromImage(image).scaled(
        m_RenderView->width(), m_RenderView->height(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_RenderView->setPixmap(scaled);
}

void MainWindow::OnRenderClicked()
{
    QApplication::setOverrideCursor(Qt::WaitCursor);
    RenderFrame(m_FinalRenderSettings);
    QApplication::restoreOverrideCursor();
}

void MainWindow::OnPlayPauseToggled()
{
    m_SimulationRunning = !m_SimulationRunning;
    if (m_SimulationRunning)
    {
        m_Clock.Tick(); // reset the dt baseline so resuming doesn't produce one huge physics step
        m_SimulationTimer->start();
        m_PlayPauseButton->setText("Pause");
    }
    else
    {
        m_SimulationTimer->stop();
        m_PlayPauseButton->setText("Play");
    }
}

void MainWindow::OnSimulationTick()
{
    const float dt = m_Clock.Tick();
    m_Physics.Step(m_Scene, dt);
    RenderFrame(m_PreviewSettings);
}

void MainWindow::OnRenderViewClicked(QPoint position, Qt::MouseButton button)
{
    const QPixmap pixmap = m_RenderView->pixmap();
    if (pixmap.isNull() || pixmap.width() <= 0 || pixmap.height() <= 0)
        return;

    const float u = 2.0f * (static_cast<float>(position.x()) / static_cast<float>(pixmap.width()))  - 1.0f;
    const float v = 1.0f - 2.0f * (static_cast<float>(position.y()) / static_cast<float>(pixmap.height()));
    const RT::Ray ray = m_Scene.SceneCamera.GenerateRay(u, v);

    if (const auto hit = m_Scene.Raycast(ray))
    {
        if (SceneObject* object = m_Scene.FindObject(hit->ObjectId))
        {
            if (button == Qt::LeftButton && object->Body)
            {
                // Push: shove it away from the camera, with a little lift.
                object->Body->Velocity += ray.Direction * 4.0f + Vec3(0.0f, 2.0f, 0.0f);
            }
            else if (button == Qt::RightButton && !std::holds_alternative<Plane>(object->Geometry))
            {
                // Promote a static object to dynamic so it can be picked up too.
                if (!object->Body)
                    object->Body = Rigidbody{};
                object->Body->Velocity += Vec3(0.0f, 3.0f, 0.0f);
            }
        }
    }
    else if (button == Qt::LeftButton)
    {
        // Missed everything — drop a new sphere along the clicked ray.
        const MaterialID material = m_Scene.GetMaterials().front().Id;
        const Vec3 spawnPoint = ray.At(6.0f);
        const ObjectID id = m_Scene.AddSphere(spawnPoint, 0.4f, material);
        m_Scene.FindObject(id)->Body = Rigidbody{};
        RefreshObjectList();
    }

    if (!m_SimulationTimer->isActive())
        RenderFrame(m_PreviewSettings); // reflect the change immediately even while paused
}
