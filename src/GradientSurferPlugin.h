#pragma once

#include <ViewPlugin.h>

#include "Computation.h"
#include "Experiments.h"
#include "SettingsAction.h"

/**
 * View plugin for comparing gene-expression data across two point datasets.
 * The view coordinates its settings, computations, and experiment actions.
 */
class GradientSurferPlugin : public mv::plugin::ViewPlugin
{
    Q_OBJECT

public:
    /**
     * Create a view plugin instance.
     * @param factory Factory that created the plugin.
     */
    GradientSurferPlugin(const mv::plugin::PluginFactory* factory);

    /** Destroy the view plugin. */
    ~GradientSurferPlugin() override = default;

    /** Called by ManiVault after the view plugin has been created. */
    void init() override;

public: // Serialization

    /**
     * Restore the view and its settings from a variant map.
     * @param variantMap Serialized view state.
     */
    void fromVariantMap(const QVariantMap& variantMap) override;

    /**
     * Serialize the view and its settings to a variant map.
     * @return Serialized view state.
     */
    QVariantMap toVariantMap() const override;

protected:
    SettingsAction _settingsAction;
    Computation _computation;
    Experiments _experiments;

};

/** Factory used by ManiVault to create Gradient Surfer views. */
class GradientSurferPluginFactory : public mv::plugin::ViewPluginFactory
{
    Q_INTERFACES(mv::plugin::ViewPluginFactory mv::plugin::PluginFactory)
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "studio.manivault.GradientSurferPlugin"
                      FILE "PluginInfo.json")

public:
    /** Create the ManiVault factory for Gradient Surfer views. */
    GradientSurferPluginFactory();

    /** Create a new Gradient Surfer view. */
    mv::plugin::ViewPlugin* produce() override;

    /** Return the data types accepted by this view. */
    mv::DataTypes supportedDataTypes() const override;

    /**
     * Get plugin trigger actions given \p datasets
     * @param datasets Vector of input datasets
     * @return Vector of plugin trigger actions
     */
    mv::gui::PluginTriggerActions getPluginTriggerActions(const mv::Datasets& datasets) const override;
};
