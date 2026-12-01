#include "GradientSurferPlugin.h"

#include <util/Serialization.h>

#include <QAbstractItemModel>
#include <QApplication>
#include <QHeaderView>
#include <QLabel>
#include <QSizePolicy>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

using namespace mv;
using namespace mv::plugin;
using namespace mv::gui;

GradientSurferPlugin::GradientSurferPlugin(const PluginFactory* factory) :
    ViewPlugin(factory),
    _settingsAction(*this),
    _computation(*this, _settingsAction),
    _experiments(*this, _settingsAction, _computation)
{
    getLearningCenterAction().addVideos(QStringList({ "Practitioner", "Developer" }));
}

void GradientSurferPlugin::init()
{
    qApp->setStyleSheet("QToolTip { color: black; background: #ffffe1; border: 1px solid black; }");

    // Dataset and experiment options are shown only when advanced options are enabled.
    GroupsAction* groupForAction = new GroupsAction(this, "Settings");
    _settingsAction.getDataset1OptionsHolder().setExpanded(false);
    _settingsAction.getDataset2OptionsHolder().setExpanded(false);
    _settingsAction.getCustomizationOptionsHolder().setExpanded(false);
    _settingsAction.getExperimentOptionsHolder().setExpanded(false);
    _settingsAction.getCommonOptionsHolder().setExpanded(true);

    groupForAction->addGroupAction(&_settingsAction.getCommonOptionsHolder());
    groupForAction->addGroupAction(&_settingsAction.getCustomizationOptionsHolder());

    addDockingAction(groupForAction, nullptr, gui::DockAreaFlag::Left, true, gui::AutoHideLocation::Left);

    connect(
        &_settingsAction.getCommonOptionsHolder().getShowAdvancedOptions(),
        &ToggleAction::toggled,
        this,
        [this, groupForAction]() {
            const bool showAdvancedOptions =
                _settingsAction.getCommonOptionsHolder().getShowAdvancedOptions().isChecked();

            if (showAdvancedOptions) {
                groupForAction->addGroupAction(&_settingsAction.getDataset1OptionsHolder());
                groupForAction->addGroupAction(&_settingsAction.getDataset2OptionsHolder());
                groupForAction->addGroupAction(&_settingsAction.getExperimentOptionsHolder());
            }
            else {
                groupForAction->removeGroupAction(&_settingsAction.getDataset1OptionsHolder());
                groupForAction->removeGroupAction(&_settingsAction.getDataset2OptionsHolder());
                groupForAction->removeGroupAction(&_settingsAction.getExperimentOptionsHolder());
            }
        }
    );

    // Give empty tables a small model so the dock widgets retain a useful size.
    auto ensureTableModel = [](QTableView* table) {
        if (table && !table->model()) {
            table->setModel(new QStandardItemModel(5, 3, table));
        }
    };
    ensureTableModel(_settingsAction.getTableView0Action());
    ensureTableModel(_settingsAction.getTableView1Action());
    ensureTableModel(_settingsAction.getTableView2Action());

    auto createTableWidget = [this](QTableView* tableView) {
        QWidget* contentWidget = new QWidget();
        QVBoxLayout* layout = new QVBoxLayout(contentWidget);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        // A proxy model filters rows without changing the source table model.
        QSortFilterProxyModel* proxyModel = new QSortFilterProxyModel(tableView);
        proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
        proxyModel->setSourceModel(tableView->model());
        tableView->setModel(proxyModel);

        // Keep row heights compact when the source model changes.
        auto enforceRowHeight = [tableView]() {
            tableView->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
            tableView->verticalHeader()->setDefaultSectionSize(18);
        };
        QObject::connect(proxyModel, &QAbstractItemModel::modelReset, tableView, enforceRowHeight);
        QObject::connect(proxyModel, &QAbstractItemModel::layoutChanged, tableView, enforceRowHeight);
        enforceRowHeight();

        // Debounce keystrokes to avoid filtering on every character.
        QTimer* filterDelayTimer = new QTimer(tableView);
        filterDelayTimer->setSingleShot(true);
        filterDelayTimer->setInterval(300); // 300 ms delay

        QObject::connect(
            &_settingsAction.getCommonOptionsHolder().getTableSearchBoxAction(),
            &StringAction::stringChanged,
            proxyModel,
            [proxyModel, filterDelayTimer](const QString& text) {
                filterDelayTimer->stop();
                QObject::disconnect(filterDelayTimer, nullptr, nullptr, nullptr);
                QObject::connect(
                    filterDelayTimer,
                    &QTimer::timeout,
                    proxyModel,
                    [proxyModel, text]() {
                        proxyModel->setFilterFixedString(text);
                    }
                );
                filterDelayTimer->start();
            }
        );

        layout->addWidget(tableView, 1);

        return contentWidget;
    };
    // The selected-gene table and status bar live in the main view.
    {
        QWidget& mainWidget = getWidget();

        // Add header label
        _settingsAction.getSelectionTableHeaderLabel() = new QLabel("Selected Cells Gene Table", &mainWidget);

        QVBoxLayout* mainLayout = new QVBoxLayout();
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        _settingsAction.getSelectionTableHeaderLabel()->setAlignment(Qt::AlignCenter);
        _settingsAction.getSelectionTableHeaderLabel()->setWordWrap(true);
        _settingsAction.getSelectionTableHeaderLabel()->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        mainLayout->addWidget(_settingsAction.getSelectionTableHeaderLabel(), 0);

        mainLayout->addWidget(createTableWidget(_settingsAction.getTableView0Action()), 1);
        mainLayout->addWidget(_settingsAction.getCommonOptionsHolder().getStatusBarAction()->createWidget(&getWidget()), 0);

        mainWidget.setLayout(mainLayout);
    }

    // Keep each dataset's full gene table in its own dock.
    auto* table1Action = new mv::gui::WidgetAction(this, "All Cells Gene Table 1");
    table1Action->setWidgetConfigurationFunction(
        [createTableWidget, this](mv::gui::WidgetAction*, QWidget* parent) {
            auto layout = new QVBoxLayout(parent);

            layout->setContentsMargins(0, 0, 0, 0);
            if (!_settingsAction.getTable1HeaderLabel())
            {
                _settingsAction.getTable1HeaderLabel() = new QLabel(parent);
            }
            _settingsAction.getTable1HeaderLabel()->setText("All Cells Gene Table 1");

            layout->addWidget(_settingsAction.getTable1HeaderLabel(), 0);

            layout->addWidget(createTableWidget(_settingsAction.getTableView1Action()));
        }
    );
    addDockingAction(table1Action, nullptr, gui::DockAreaFlag::Right, true, gui::AutoHideLocation::Right);
    auto* table2Action = new mv::gui::WidgetAction(this, "All Cells Gene Table 2");
    table2Action->setWidgetConfigurationFunction(
        [createTableWidget, this](mv::gui::WidgetAction*, QWidget* parent) {
            auto layout = new QVBoxLayout(parent);

            layout->setContentsMargins(0, 0, 0, 0);
            if (!_settingsAction.getTable2HeaderLabel())
            {
                _settingsAction.getTable2HeaderLabel() = new QLabel(parent);
            }
            _settingsAction.getTable2HeaderLabel()->setText("All Cells Gene Table 2");
            layout->addWidget(_settingsAction.getTable2HeaderLabel(), 0);
            layout->addWidget(createTableWidget(_settingsAction.getTableView2Action()));
        }
    );
    addDockingAction(table2Action, nullptr, gui::DockAreaFlag::Right, true, gui::AutoHideLocation::Right);
}

GradientSurferPluginFactory::GradientSurferPluginFactory()
{
    setIconByName("layer-group");
    getPluginMetadata().setDescription("Gradient surfer plugin");
    getPluginMetadata().setSummary("This plugin shows gradient surfer plugin in ManiVault Studio.");
    getPluginMetadata().setCopyrightHolder({ "BioVault (Biomedical Visual Analytics Unit LUMC - TU Delft)" });
    getPluginMetadata().setAuthors({});
    getPluginMetadata().setOrganizations({
        { "LUMC", "Leiden University Medical Center", "https://www.lumc.nl/en/" },
        { "TU Delft", "Delft university of technology", "https://www.tudelft.nl/" }
    });
    getPluginMetadata().setLicenseText("This plugin is distributed under the [LGPL v3.0](https://www.gnu.org/licenses/lgpl-3.0.en.html) license.");
}

ViewPlugin* GradientSurferPluginFactory::produce()
{
    return new GradientSurferPlugin(this);
}

mv::DataTypes GradientSurferPluginFactory::supportedDataTypes() const
{
    DataTypes supportedTypes;

    // This gradient surfer plugin is compatible with points datasets
    supportedTypes.append(PointType);

    return supportedTypes;
}

mv::gui::PluginTriggerActions GradientSurferPluginFactory::getPluginTriggerActions(const mv::Datasets&) const
{
    // The view is launched from the visualization menu and adds no dataset actions.
    return {};
}

void GradientSurferPlugin::fromVariantMap(const QVariantMap& variantMap)
{
    ViewPlugin::fromVariantMap(variantMap);
    mv::util::variantMapMustContain(variantMap, "GradientSurfer:Settings");
    _settingsAction.fromVariantMap(variantMap["GradientSurfer:Settings"].toMap());
}

QVariantMap GradientSurferPlugin::toVariantMap() const
{
    QVariantMap variantMap = ViewPlugin::toVariantMap();

    _settingsAction.insertIntoVariantMap(variantMap);
    return variantMap;
}
