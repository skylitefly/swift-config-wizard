// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ported from neoswift's src/gui/components/firstmodelsetcomponent.{h,cpp,ui} (fork of
// swift-project/pilotclient). Upstream's page only ever handles one simulator inline; the fork's real
// improvement - and the reason this page exists in the plan's "worst UX, now fixed" list - is a model
// set overview table (one row per simulator that already has a model set) with Add/Delete, where Add
// launches a small guided wizard (pick simulator -> scan -> pick providers -> preview -> save) instead
// of the fiddly inline form. The original single-simulator inline UI is kept in the .ui file but
// hidden (ui->fr_Info / ui->gl_FirstModelSet) and its logic is still used *by* the guided wizard's
// scan step, exactly as upstream built it - only the top-level page changed shape.

#ifndef SWIFTCFG_PAGES_FIRSTMODELSETCOMPONENT_H
#define SWIFTCFG_PAGES_FIRSTMODELSETCOMPONENT_H

#include <QFrame>
#include <QWizardPage>

#include "core/application/applicationsettings.h"
#include "gui/overlaymessagesframe.h"
#include "misc/logcategories.h"
#include "misc/simulation/aircraftmodelloader.h"
#include "misc/simulation/settings/simulatorsettings.h"
#include "misc/simulation/simulatorinfo.h"

class QPushButton;
class QTableWidget;

namespace Ui
{
    class CFirstModelSetComponent;
}
namespace swift::gui::components
{
    class CDbOwnModelsDialog;
    class CDbOwnModelsComponent;
    class CDbOwnModelSetDialog;
    class CDbOwnModelSetComponent;
} // namespace swift::gui::components

namespace swiftcfg::pages
{
    //! Create/manage model sets, one per simulator
    class CFirstModelSetComponent : public swift::gui::COverlayMessagesFrame
    {
        Q_OBJECT

    public:
        //! Log categories
        static const QStringList &getLogCategories();

        explicit CFirstModelSetComponent(QWidget *parent = nullptr);
        ~CFirstModelSetComponent() override;

    private:
        QScopedPointer<Ui::CFirstModelSetComponent> ui;
        QScopedPointer<swift::gui::components::CDbOwnModelsDialog> m_modelsDialog;
        QScopedPointer<swift::gui::components::CDbOwnModelSetDialog> m_modelSetDialog;
        swift::misc::simulation::settings::CMultiSimulatorSettings m_simulatorSettings { this };
        QTableWidget *m_modelSetTable = nullptr;
        QPushButton *m_pbAddModelSet = nullptr;
        QPushButton *m_pbDeleteModelSet = nullptr;

        //! Reload the model-set overview table
        void reloadModelSetTable();

        //! Create a new model set with the guided wizard
        void addModelSet();

        //! Delete the selected model set
        void deleteSelectedModelSet();

        //! Selected simulator in the model-set table
        swift::misc::simulation::CSimulatorInfo selectedModelSetSimulator() const;

        //! Simulator has been changed (drives the hidden inline UI used by the guided wizard's scan step)
        void onSimulatorChanged(const swift::misc::simulation::CSimulatorInfo &simulator);

        //! Simulator settings changed
        void onSettingsChanged(const swift::misc::simulation::CSimulatorInfo &simulator);

        //! Models have been loaded
        void onModelsLoaded(const swift::misc::simulation::CSimulatorInfo &simulator, int count);

        //! Asynchronously call onSettingsChanged
        void triggerSettingsChanged(const swift::misc::simulation::CSimulatorInfo &simulator);

        //! Direct access to component
        const swift::gui::components::CDbOwnModelsComponent *modelsComponent() const;

        //! Direct access to component
        const swift::gui::components::CDbOwnModelSetComponent *modelSetComponent() const;

        //! Direct access to component's loader
        swift::misc::simulation::IAircraftModelLoader *modelLoader() const;

        //! Open own models dialog
        void openOwnModelsDialog();

        //! Own model set dialog
        void openOwnModelSetDialog();

        //! Change model directory
        void changeModelDirectory();

        //! Create the model set (from the hidden inline UI, used by the guided wizard)
        void createModelSet();

        //! Main window or this
        QWidget *mainWindow();
    };

    //! Wizard page for CFirstModelSetComponent
    class CFirstModelSetWizardPage : public QWizardPage
    {
        Q_OBJECT

    public:
        using QWizardPage::QWizardPage;

        //! Set config
        void setFirstModelSet(CFirstModelSetComponent *firstModelSet) { m_firstModelSet = firstModelSet; }

        //! \copydoc QWizardPage::validatePage
        bool validatePage() override;

    private:
        CFirstModelSetComponent *m_firstModelSet = nullptr;
    };
} // namespace swiftcfg::pages

#endif // SWIFTCFG_PAGES_FIRSTMODELSETCOMPONENT_H
