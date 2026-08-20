// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ported from neoswift's src/gui/components/copysettingsandcachescomponent.{h,cpp,ui} (fork of
// swift-project/pilotclient), with one deliberate reversion: the fork rewired this page's network
// section onto its own private FSD-autodiscovery types (TNetworks/CNetworkList/TLastNetwork), which
// upstream swift cannot read. This port keeps upstream's own network settings unchanged
// (TTrafficServers/CServerList, TLastServer, TVatsimLastServer - see misc/network/settings/
// serversettings.h and misc/network/data/lastserver.h) and carries over only the fork's genuine,
// data-model-independent improvements: MSFS/MSFS2024/FS9/FG simulator-settings checkboxes (FS9 in
// particular was a real gap in upstream - the setting existed but had no checkbox wired to it at
// all), and "copy" -> "import" wording throughout.

#ifndef SWIFTCFG_PAGES_COPYSETTINGSANDCACHESCOMPONENT_H
#define SWIFTCFG_PAGES_COPYSETTINGSANDCACHESCOMPONENT_H

#include <QCheckBox>
#include <QList>
#include <QScopedPointer>
#include <QWizardPage>

#include "core/application/applicationsettings.h"
#include "core/application/updatesettings.h"
#include "core/audio/audiosettings.h"
#include "core/data/launchersetup.h"
#include "core/data/vatsimsetup.h"
#include "gui/overlaymessagesframe.h"
#include "gui/settings/dockwidgetsettings.h"
#include "gui/settings/guisettings.h"
#include "gui/settings/textmessagesettings.h"
#include "gui/settings/viewupdatesettings.h"
#include "misc/applicationinfo.h"
#include "misc/audio/audiosettings.h"
#include "misc/directories.h"
#include "misc/network/data/lastserver.h"
#include "misc/network/settings/serversettings.h"
#include "misc/simulation/data/lastmodel.h"
#include "misc/simulation/data/modelcaches.h"
#include "misc/simulation/settings/modelsettings.h"
#include "misc/simulation/settings/simulatorsettings.h"

namespace Ui
{
    class CCopySettingsAndCachesComponent;
}
namespace swiftcfg::pages
{
    //! Copy settings and caches from a previous swift installation
    class CCopySettingsAndCachesComponent : public swift::gui::COverlayMessagesFrame
    {
        Q_OBJECT

    public:
        explicit CCopySettingsAndCachesComponent(QWidget *parent = nullptr);
        ~CCopySettingsAndCachesComponent() override;

        //! Reload other versions
        void reloadOtherVersions(int deferMs = -1);

    private:
        void onOtherVersionChanged(const swift::misc::CApplicationInfo &info);

        void initAll();
        void initAudio();
        void initNetwork();
        void initUi();
        void initSimulator();
        void initMisc();
        void initModel();

        //! Import; returns number of settings imported
        int copy();

        void selectAll();
        void deselectAll();

        QList<QCheckBox *> checkBoxes() const;
        bool parsingMessage(bool success, const QString &msg, const QString &value);
        void displayStatusMessage(const swift::misc::CStatusMessage &msg, const QString &value);
        void allCheckBoxesReadOnly();
        static void readOnlyCheckbox(QCheckBox *cb, bool readOnly);
        static QString checkBoxText(const QString &text, bool setting);

        QScopedPointer<Ui::CCopySettingsAndCachesComponent> ui;

        swift::misc::CSetting<swift::core::audio::TInputDevice> m_settingsAudioInputDevice { this };
        swift::misc::CSetting<swift::core::audio::TOutputDevice> m_settingsAudioOutputDevice { this };
        swift::misc::CSetting<swift::gui::settings::TGeneralGui> m_settingsGuiGeneral { this };
        swift::misc::CSetting<swift::gui::settings::TDockWidget> m_settingsDockWidget { this };
        swift::misc::CSetting<swift::gui::settings::TViewUpdateSettings> m_settingsViewUpdate { this };
        swift::misc::CSetting<swift::gui::settings::TBackgroundConsolidation> m_settingsConsolidation { this };
        swift::misc::CSetting<swift::gui::settings::TextMessageSettings> m_settingsTextMessage { this };
        swift::misc::CSetting<swift::core::application::TEnabledSimulators> m_settingsEnabledSimulators { this };
        swift::misc::CSetting<swift::core::application::TActionHotkeys> m_settingsActionHotkeys { this };
        swift::misc::CSetting<swift::misc::audio::TSettings> m_settingsAudio { this };
        swift::misc::CSetting<swift::misc::settings::TDirectorySettings> m_settingsDirectories { this };
        swift::misc::CSetting<swift::misc::network::settings::TTrafficServers> m_settingsNetworkServers { this };
        swift::misc::CSetting<swift::misc::simulation::settings::TSimulatorFsx> m_settingsSimulatorFsx { this };
        swift::misc::CSetting<swift::misc::simulation::settings::TSimulatorFs9> m_settingsSimulatorFs9 { this };
        swift::misc::CSetting<swift::misc::simulation::settings::TSimulatorP3D> m_settingsSimulatorP3D { this };
        swift::misc::CSetting<swift::misc::simulation::settings::TSimulatorXP> m_settingsSimulatorXPlane { this };
        swift::misc::CSetting<swift::misc::simulation::settings::TSimulatorMsfs> m_settingsSimulatorMsfs { this };
        swift::misc::CSetting<swift::misc::simulation::settings::TSimulatorMsfs2024> m_settingsSimulatorMsfs2024 {
            this
        };
        swift::misc::CSetting<swift::misc::simulation::settings::TSimulatorFG> m_settingsSimulatorFG { this };
        swift::misc::CSetting<swift::misc::simulation::settings::TModel> m_settingsModel { this };

        swift::misc::CData<swift::core::data::TVatsimLastServer> m_cacheLastVatsimServer { this };
        swift::misc::CData<swift::core::data::TLauncherSetup> m_cacheLauncherSetup { this };
        swift::misc::CData<swift::core::data::TVatsimSetup> m_cacheVatsimSetup { this };
        swift::misc::CData<swift::misc::network::data::TLastServer> m_cacheLastNetworkServer { this };
        swift::misc::CData<swift::misc::simulation::data::TSimulatorLastSelection> m_cacheModelSetCurrentSimulator {
            this
        };
        swift::misc::CData<swift::misc::simulation::data::TModelCacheLastSelection> m_cacheModelsCurrentSimulator {
            this
        };
        swift::misc::CData<swift::misc::simulation::data::TLastModel> m_cacheLastAircraftModel { this };
    };

    //! Wizard page for CCopySettingsAndCachesComponent
    class CCopySettingsAndCachesWizardPage : public QWizardPage
    {
    public:
        using QWizardPage::QWizardPage;

        //! Set config
        void setConfigComponent(CCopySettingsAndCachesComponent *config) { m_copyCachesAndSettings = config; }

        //! \copydoc QWizardPage::initializePage
        void initializePage() override;

        //! \copydoc QWizardPage::validatePage
        bool validatePage() override;

    private:
        CCopySettingsAndCachesComponent *m_copyCachesAndSettings = nullptr;
    };
} // namespace swiftcfg::pages

#endif // SWIFTCFG_PAGES_COPYSETTINGSANDCACHESCOMPONENT_H
