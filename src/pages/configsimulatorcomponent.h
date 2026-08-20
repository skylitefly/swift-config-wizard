// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ported from neoswift's src/gui/components/configsimulatorcomponent.{h,cpp,ui} (fork of
// swift-project/pilotclient). The fork's change: this page is now select-only (checkboxes for which
// simulators you use); per-simulator path setup moved to the new CConfigSimulatorSetupComponent
// (configsimulatorsetupcomponent.h) instead of being embedded here as CSettingsSimulatorBasicsComponent.

#ifndef SWIFTCFG_PAGES_CONFIGSIMULATORCOMPONENT_H
#define SWIFTCFG_PAGES_CONFIGSIMULATORCOMPONENT_H

#include <QFrame>
#include <QScopedPointer>
#include <QWizardPage>

#include "core/application/applicationsettings.h"
#include "misc/simulation/data/modelcaches.h"

namespace Ui
{
    class CConfigSimulatorComponent;
}
namespace swiftcfg::pages
{
    //! Simulator selection (which simulator(s) do you use)
    class CConfigSimulatorComponent : public QFrame
    {
        Q_OBJECT

    public:
        explicit CConfigSimulatorComponent(QWidget *parent = nullptr);
        ~CConfigSimulatorComponent() override;

        //! Save data
        void save();

        //! Has unsaved changes
        bool hasUnsavedChanges() const;

        //! Reset the flag
        void resetUnsavedChanges();

    private:
        void preselectSimulators();
        QStringList selectedSimsToPluginIds();

        swift::misc::CSetting<swift::core::application::TEnabledSimulators> m_enabledSimulators { this };
        swift::misc::simulation::data::CModelSetCaches m_modelSets { true, this };
        QScopedPointer<Ui::CConfigSimulatorComponent> ui;
    };

    //! Wizard page for CConfigSimulatorComponent
    class CConfigSimulatorWizardPage : public QWizardPage
    {
        Q_OBJECT

    public:
        using QWizardPage::QWizardPage;

        //! Set config
        void setConfigComponent(CConfigSimulatorComponent *config) { m_config = config; }

        //! \copydoc QWizardPage::initializePage
        void initializePage() override;

        //! \copydoc QWizardPage::validatePage
        bool validatePage() override;

    private:
        CConfigSimulatorComponent *m_config = nullptr;
    };
} // namespace swiftcfg::pages

#endif // SWIFTCFG_PAGES_CONFIGSIMULATORCOMPONENT_H
