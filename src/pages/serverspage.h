// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SWIFTCFG_PAGES_SERVERSPAGE_H
#define SWIFTCFG_PAGES_SERVERSPAGE_H

#include <QWizardPage>

#include "misc/network/server.h"
#include "misc/network/serverlist.h"
#include "misc/network/settings/serversettings.h"
#include "misc/settingscache.h"

class QListWidget;
class QListWidgetItem;
class QLineEdit;
class QSpinBox;
class QLabel;
class QPushButton;
class QToolButton;
class QComboBox;
class QCheckBox;
class QGroupBox;

namespace swiftcfg::pages
{
    //! Redesigned server management page: a left list bound to CServerList *index* (never name - see
    //! class comment on why upstream's CSettingsNetworkServersComponent name-matching is a trap we
    //! deliberately avoid), with a right-hand detail form that edits in place.
    //!
    //! Deliberately NOT a port of any fork or upstream network component: the fork's page is built on
    //! a private FSD-autodiscovery data model upstream swift can't read, and upstream's own
    //! CSettingsNetworkServersComponent uses a confusing table + inline form + Save/Remove-by-name UI
    //! (see project plan for the full rationale). This is a from-scratch page against the plain
    //! upstream CServer/CServerList/CFsdSetup data model.
    class CServersPage : public QWizardPage
    {
        Q_OBJECT

    public:
        explicit CServersPage(QWidget *parent = nullptr);

        //! \copydoc QWizardPage::initializePage
        void initializePage() override;

        //! \copydoc QWizardPage::validatePage
        bool validatePage() override;

    private:
        // -- list / selection --
        void reloadFromSettings();
        void refreshListLabels();
        void onSelectionAboutToChange(int newRow);
        void onSelectionChanged();
        void addServer();
        void removeServer();

        // -- detail form --
        void loadFormFromServer(const swift::misc::network::CServer &server);
        swift::misc::network::CServer serverFromForm(const swift::misc::network::CServer &base) const;
        void markDirty();
        void updateButtonsEnabled();
        void applyChanges();
        void revertChanges();

        //! Field-level validation. Returns true if the CURRENT form contents are savable; populates
        //! m_errorLabel with the first problem found (or clears it).
        bool validateForm();

        int currentIndex() const;

        //! Ask Apply / Discard / Cancel for unsaved changes. Returns false if the caller (selection
        //! change or wizard navigation) should be aborted.
        bool confirmDiscardIfDirty();

        swift::misc::CSetting<swift::misc::network::settings::TTrafficServers> m_serversSetting { this };
        swift::misc::CSetting<swift::misc::network::settings::TCurrentTrafficServer> m_currentServerSetting { this };

        swift::misc::network::CServerList m_servers;
        bool m_dirty = false;
        bool m_suppressFormSignals = false;

        QListWidget *m_list = nullptr;
        QPushButton *m_addButton = nullptr;
        QPushButton *m_removeButton = nullptr;

        QLineEdit *m_nameEdit = nullptr;
        QLineEdit *m_addressEdit = nullptr;
        QSpinBox *m_portSpin = nullptr;
        QLineEdit *m_descriptionEdit = nullptr;

        QLineEdit *m_pilotIdEdit = nullptr;
        QLineEdit *m_passwordEdit = nullptr;
        QToolButton *m_passwordRevealButton = nullptr;
        QLineEdit *m_realNameEdit = nullptr;
        QLineEdit *m_homeBaseEdit = nullptr;

        QGroupBox *m_advancedBox = nullptr;
        QComboBox *m_textCodecCombo = nullptr;
        QList<QCheckBox *> m_sendReceiveBoxes;

        QLabel *m_errorLabel = nullptr;
        QPushButton *m_applyButton = nullptr;
        QPushButton *m_revertButton = nullptr;
    };
} // namespace swiftcfg::pages

#endif // SWIFTCFG_PAGES_SERVERSPAGE_H
