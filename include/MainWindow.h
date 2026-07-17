
#pragma once

#include <QMainWindow>
#include <QListWidget>
#include <QLabel>
#include <QFormLayout>
#include <QPushButton>
#include <QToolButton>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QTimer>

#include "Scene.h"
#include "Renderer.h"
#include "Physics.h"
#include "Clock.h"
#include "RenderView.h"

// UI only. All rendering/scene/physics logic lives in the RT:: engine
// classes — this class just wires Qt widgets to that engine and never
// contains intersection math, shading, or collision resolution itself.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void OnRenderClicked();
    void OnPlayPauseToggled();
    void OnSimulationTick();
    void OnRenderViewClicked(QPoint position, Qt::MouseButton button);
    void OnSelectionChanged();
    void OnApplyProperties();
    void OnAddSphere();
    void OnAddPlane();
    void OnAddBox();
    void OnRemoveObject();
    void OnAddMaterial();
    void OnRemoveMaterial();
    void OnObjectRenamed(QListWidgetItem* item);
    void OnMaterialRenamed(QListWidgetItem* item);

private:
    enum class SelectionKind { None, Object, Camera, Light, Material };

    void SetupUI();
    void RefreshObjectList();
    void RefreshMaterialList();
    void SelectObjectInList(RT::ObjectID id);
    void SelectMaterialInList(RT::MaterialID id);
    void ClearPropertyPanel();
    void AddPropertyRow(const QString& label, QWidget* widget);
    void AddObjectAndSelect(RT::Shape shape);
    void ShowObjectProperties(RT::ObjectID id);
    void ShowCameraProperties();
    void ShowLightProperties();
    void ShowMaterialProperties(RT::MaterialID id);
    void RenderFrame(const RT::RenderSettings& settings);

    // --- Layout containers -------------------------------------------------
    QWidget* m_CentralWidget = nullptr;

    QListWidget* m_ObjectList   = nullptr;
    QListWidget* m_CameraList   = nullptr;
    QListWidget* m_LightList    = nullptr;
    QListWidget* m_MaterialList = nullptr;

    QToolButton* m_AddObjectButton      = nullptr; // dropdown menu: Sphere / Plane / Box
    QPushButton* m_RemoveObjectButton   = nullptr;
    QPushButton* m_AddMaterialButton    = nullptr;
    QPushButton* m_RemoveMaterialButton = nullptr;

    RenderView*  m_RenderView     = nullptr;
    QFormLayout* m_PropertyLayout = nullptr;
    QPushButton* m_ApplyButton    = nullptr;
    QPushButton* m_RenderButton   = nullptr; // one-shot high-quality "Final Render"
    QPushButton* m_PlayPauseButton = nullptr; // starts/stops the live physics + preview loop

    // Reused property widgets — shown/hidden per selection kind.
    QDoubleSpinBox* m_PosX = nullptr;
    QDoubleSpinBox* m_PosY = nullptr;
    QDoubleSpinBox* m_PosZ = nullptr;
    QDoubleSpinBox* m_Radius = nullptr;
    QDoubleSpinBox* m_NormalX = nullptr; // Plane
    QDoubleSpinBox* m_NormalY = nullptr;
    QDoubleSpinBox* m_NormalZ = nullptr;
    QDoubleSpinBox* m_MaxX = nullptr;    // Box (m_PosX/Y/Z double as the Min corner)
    QDoubleSpinBox* m_MaxY = nullptr;
    QDoubleSpinBox* m_MaxZ = nullptr;
    QDoubleSpinBox* m_Fov = nullptr;
    QDoubleSpinBox* m_ColorR = nullptr;
    QDoubleSpinBox* m_ColorG = nullptr;
    QDoubleSpinBox* m_ColorB = nullptr;
    QDoubleSpinBox* m_Reflectivity = nullptr;
    QDoubleSpinBox* m_Specular = nullptr;
    QDoubleSpinBox* m_Shininess = nullptr;
    QComboBox*      m_MaterialCombo = nullptr;

    // Physics widgets — only shown for Sphere/Box objects (Plane is always static).
    QCheckBox*      m_PhysicsEnabled = nullptr;
    QDoubleSpinBox* m_Mass           = nullptr;
    QDoubleSpinBox* m_Restitution    = nullptr;

    // --- Engine state --------------------------------------------------
    RT::Scene          m_Scene;
    RT::PhysicsWorld    m_Physics;
    RT::Clock           m_Clock;
    RT::RenderSettings  m_FinalRenderSettings; // high quality, one-shot
    RT::RenderSettings  m_PreviewSettings;      // low quality, runs every simulation tick
    QTimer*             m_SimulationTimer = nullptr;
    bool                m_SimulationRunning = false;

    SelectionKind   m_SelectionKind      = SelectionKind::None;
    RT::ObjectID    m_SelectedObjectId   = RT::InvalidObjectID;
    RT::MaterialID  m_SelectedMaterialId = RT::InvalidMaterialID;
};
