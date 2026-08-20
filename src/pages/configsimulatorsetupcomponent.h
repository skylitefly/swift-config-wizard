// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ported from neoswift's src/gui/components/configsimulatorsetupcomponent.{h,cpp} (fork of
// swift-project/pilotclient). This component has no upstream equivalent at all - upstream's wizard
// never separated "which simulators" from "where are they installed"; the fork split that into two
// wizard pages (CConfigSimulatorComponent for selection, this one for per-simulator paths), reusing
// upstream's own CSettingsSimulatorBasicsComponent as the actual per-simulator editor, one per tab.

#ifndef SWIFTCFG_PAGES_CONFIGSIMULATORSETUPCOMPONENT_H
#define SWIFTCFG_PAGES_CONFIGSIMULATORSETUPCOMPONENT_H

#include <QFrame>
#include <QTabWidget>
#include <QWizardPage>

#include "core/application/applicationsettings.h"
#include "misc/simulation/simulatorinfo.h"

namespace swiftcfg::pages
{
    //! Per-simulator path configuration, one tab per enabled simulator.
    //! Tabs are built dynamically from the enabled-simulators setting.
    class CConfigSimulatorSetupComponent : public QFrame
    {
        Q_OBJECT

    public:
        explicit CConfigSimulatorSetupComponent(QWidget *parent = nullptr);
        ~CConfigSimulatorSetupComponent() override = default;

        //! Read enabled-simulators setting and rebuild tabs
        void initializeTabs();

        //! Save all per-simulator settings
        void saveAll();

        //! Has unsaved changes in any tab
        bool hasUnsavedChanges() const;

        //! Reset unsaved-changes flag in all tabs
        void resetUnsavedChanges();

    private:
        void addSimulatorTab(const swift::misc::simulation::CSimulatorInfo &sim);

        QTabWidget *m_tabWidget = nullptr;
        swift::misc::CSetting<swift::core::application::TEnabledSimulators> m_enabledSimulators { this };
    };

    //! Wizard page for CConfigSimulatorSetupComponent
    class CConfigSimulatorSetupWizardPage : public QWizardPage
    {
        Q_OBJECT

    public:
        using QWizardPage::QWizardPage;

        //! Set config component
        void setConfigComponent(CConfigSimulatorSetupComponent *config) { m_config = config; }

        //! \copydoc QWizardPage::initializePage
        void initializePage() override;

        //! \copydoc QWizardPage::validatePage
        bool validatePage() override;

    private:
        CConfigSimulatorSetupComponent *m_config = nullptr;
    };
} // namespace swiftcfg::pages

#endif // SWIFTCFG_PAGES_CONFIGSIMULATORSETUPCOMPONENT_H
