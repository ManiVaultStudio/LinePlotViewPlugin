#pragma once

#include <ViewPlugin.h>

#include "SettingsAction.h"
#include <Dataset.h>
#include <PointData/PointData.h>
#include <QTimer>
#include <QVariantMap>

#include "LinePlotTypes.h"

/** All plugin related classes are in the ManiVault plugin namespace */
using namespace mv::plugin;

/** Plugin actions and trigger types are located in the ManiVault gui namespace.
 */
using namespace mv::gui;

class LineChartWidget;
/**
 * Displays selected point dimensions in a native line chart, with optional
 * normalization, smoothing, sorting, and dataset based coloring.
 */
class LinePlotViewPlugin : public ViewPlugin {
    Q_OBJECT

public:
    /**
     * Constructor
     * @param factory Pointer to the plugin factory
     */
    LinePlotViewPlugin(const PluginFactory *factory);

    /** Destructor */
    ~LinePlotViewPlugin() override = default;

    /** Initialize the settings controls, chart widget, and update connections. */
    void init() override;

    /** Store a private reference to the data set that should be displayed */
    void loadData(const mv::Datasets &datasets) override;

public slots:
    /** Rebuild and redraw the chart after a setting changes. */
    void updateChartTrigger();
    void dataConvertChartUpdate();

public:
    void fromVariantMap(const QVariantMap &variantMap) override;
    QVariantMap toVariantMap() const override;

private:
    LineChartWidget *_lineChartWidget = nullptr; // Child of the view widget.
    mv::Dataset<Points> _currentDataSet;         // Currently displayed point dataset.
    SettingsAction _settingsAction;
    bool _isUpdating = false;
    bool _blockColorRangeTrigger = false; // Avoid updates while color limits are reset.
    QTimer _dimensionXRangeDebounceTimer;
    QTimer _dimensionYRangeDebounceTimer;
    QTimer _smoothingTypeDebounceTimer;
    QTimer _normalizationTypeDebounceTimer;
    QTimer _smoothingWindowDebounceTimer;
    QTimer _colorDatasetDebounceTimer;
    QTimer _colorPointDatasetDimensionDebounceTimer;
    QTimer _colorPointDatasetColorMapDebounceTimer;
    QTimer _colorMapRangeDebounceTimer;
};

/**
 * Creates LinePlotViewPlugin instances and advertises point dataset support.
 */
class LinePlotViewPluginFactory : public ViewPluginFactory {
    Q_INTERFACES(mv::plugin::ViewPluginFactory mv::plugin::PluginFactory)
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "studio.manivault.LinePlotViewPlugin" FILE "PluginInfo.json")

public:
    /** Default constructor */
    LinePlotViewPluginFactory();

    /** Creates an instance of the line view plugin */
    ViewPlugin *produce() override;

    /** Returns the data types that are supported by the line view plugin */
    mv::DataTypes supportedDataTypes() const override;

    /**
     * Get plugin trigger actions given \p datasets
     * @param datasets Vector of input datasets
     * @return Vector of plugin trigger actions
     */
    PluginTriggerActions getPluginTriggerActions(const mv::Datasets &datasets) const override;
};
