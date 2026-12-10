#include "SettingsAction.h"
#include "QtTooltipKit.h"

#include "LinePlotViewPlugin.h"
#include <QStringList>
using namespace mv;
using namespace mv::gui;

SettingsAction::SettingsAction(LinePlotViewPlugin &plugin)
    : WidgetAction(&plugin, "LinePlotViewPlugin"), _datasetOptionsHolder(*this), _chartOptionsHolder(*this),
      _initDisplayMessageAction(this, "Initialize Display Message") {
    setSerializationName("LinePlotViewPlugin:Settings");
    _datasetOptionsHolder.getPointDatasetAction().setSerializationName("LayerSurfer:PointDataset");
    _datasetOptionsHolder.getColorDatasetAction().setSerializationName("LayerSurfer:ClusterDataset");
    _initDisplayMessageAction.setSerializationName("LayerSurfer:InitDisplayMessage");

    _datasetOptionsHolder.getDataDimensionXSelectionAction().setSerializationName(
        "LayerSurfer:DataDimensionXSelection");
    _datasetOptionsHolder.getDataDimensionYSelectionAction().setSerializationName(
        "LayerSurfer:DataDimensionYSelection");
    _datasetOptionsHolder.getColorPointDatasetDimensionAction().setSerializationName(
        "LayerSurfer:ColorPointDatasetDimension");
    _chartOptionsHolder.getPointDatasetDimensionColorMapAction().setSerializationName(
        "LayerSurfer:PointDatasetDimensionColorMap");

    _chartOptionsHolder.getSmoothingTypeAction().setSerializationName("LayerSurfer:SmoothingType");
    _chartOptionsHolder.getNormalizationTypeAction().setSerializationName("LayerSurfer:NormalizationType");
    _chartOptionsHolder.getSmoothingWindowAction().setSerializationName("LayerSurfer:SmoothingWindow");
    _chartOptionsHolder.getChartTitleAction().setSerializationName("LayerSurfer:ChartTitle");
    _chartOptionsHolder.getSwitchAxesAction().setSerializationName("LayerSurfer:SwitchAxes");
    _chartOptionsHolder.getSortByAxisAction().setSerializationName("LayerSurfer:SortByAxis");
    _chartOptionsHolder.getShowEnvelopeAction().setSerializationName("LayerSurfer:ShowEnvelope");
    _chartOptionsHolder.getShowStatLineAction().setSerializationName("LayerSurfer:ShowStatLine");

    _datasetOptionsHolder.getPointDatasetAction().setIconByName("database");
    qttooltipkit::set(_datasetOptionsHolder.getPointDatasetAction(), tr("Point dataset"),
        tr("Select the points and numeric dimensions displayed in the line chart."));
    _datasetOptionsHolder.getColorDatasetAction().setIconByName("layer-group");
    qttooltipkit::set(_datasetOptionsHolder.getColorDatasetAction(), tr("Cluster dataset"),
        tr("Choose cluster labels used to color or group the plotted lines."));
    qttooltipkit::set(_initDisplayMessageAction, tr("Display status"),
        tr("Shows whether the selected datasets and dimensions are ready to plot."));

    qttooltipkit::set(_datasetOptionsHolder.getDataDimensionXSelectionAction(), tr("X dimension"),
        tr("Choose the dimension used for horizontal line positions."));
    qttooltipkit::set(_datasetOptionsHolder.getDataDimensionYSelectionAction(), tr("Y dimension"),
        tr("Choose the dimension whose values are plotted vertically."));
    qttooltipkit::set(_datasetOptionsHolder.getColorPointDatasetDimensionAction(), tr("Color dimension"),
        tr("Choose a numeric dimension used to color each line."));
    _chartOptionsHolder.getPointDatasetDimensionColorMapAction().setToolTip(
        "Point Dataset Dimension Color Map");

    qttooltipkit::set(_chartOptionsHolder.getSmoothingTypeAction(), tr("Smoothing method"),
        tr("Choose the method used to smooth the plotted values."));
    qttooltipkit::set(_chartOptionsHolder.getNormalizationTypeAction(), tr("Normalization"),
        tr("Choose how each line is scaled before it is displayed."));
    qttooltipkit::set(_chartOptionsHolder.getSmoothingWindowAction(), tr("Smoothing window"),
        tr("Set the number or fraction of neighboring points used for smoothing."));
    qttooltipkit::set(_chartOptionsHolder.getChartTitleAction(), tr("Chart title"),
        tr("Set the title shown above the line chart."));
    qttooltipkit::set(_chartOptionsHolder.getSwitchAxesAction(), tr("Switch axes"),
        tr("Swap the horizontal and vertical chart dimensions."));
    qttooltipkit::set(_chartOptionsHolder.getShowEnvelopeAction(), tr("Show envelope"),
        tr("Display the spread of values around the central line."));
    qttooltipkit::set(_chartOptionsHolder.getSortByAxisAction(), tr("Sort by X value"),
        tr("Order plotted values by their horizontal coordinate."));
    qttooltipkit::set(_chartOptionsHolder.getShowStatLineAction(), tr("Show statistic line"),
        tr("Display the summary statistic line across the plotted data."));
    _chartOptionsHolder.getPointDatasetDimensionColorMapAction().setIconByName("palette");

    _datasetOptionsHolder.getPointDatasetAction().setFilterFunction(
        [this](mv::Dataset<DatasetImpl> dataset) -> bool { return dataset->getDataType() == PointType; });

    _datasetOptionsHolder.getPointDatasetAction().setDefaultWidgetFlags(OptionAction::ComboBox);
    _datasetOptionsHolder.getColorDatasetAction().setDefaultWidgetFlags(OptionAction::ComboBox);
    _datasetOptionsHolder.getDataDimensionXSelectionAction().setDefaultWidgetFlags(OptionAction::ComboBox);
    _datasetOptionsHolder.getDataDimensionYSelectionAction().setDefaultWidgetFlags(OptionAction::ComboBox);
    _datasetOptionsHolder.getColorPointDatasetDimensionAction().setDefaultWidgetFlags(OptionAction::ComboBox);
    _chartOptionsHolder.getPointDatasetDimensionColorMapAction().setDefaultWidgetFlags(
        OptionAction::ComboBox);
    _datasetOptionsHolder.getColorPointDatasetDimensionAction().setDisabled(true);
    _chartOptionsHolder.getPointDatasetDimensionColorMapAction().setDisabled(true);
    _chartOptionsHolder.getSmoothingTypeAction().setDefaultWidgetFlags(OptionAction::ComboBox);
    _chartOptionsHolder.getNormalizationTypeAction().setDefaultWidgetFlags(OptionAction::ComboBox);
    _chartOptionsHolder.getSmoothingWindowAction().setDefaultWidgetFlags(IntegralAction::SpinBox |
                                                                         IntegralAction::Slider);
    _chartOptionsHolder.getChartTitleAction().setDefaultWidgetFlags(OptionAction::LineEdit);
    _chartOptionsHolder.getChartTitleAction().setString("");
    _chartOptionsHolder.getSwitchAxesAction().setDefaultWidgetFlags(ToggleAction::CheckBox);
    _chartOptionsHolder.getSwitchAxesAction().setChecked(false);
    _chartOptionsHolder.getShowEnvelopeAction().setDefaultWidgetFlags(ToggleAction::CheckBox);
    _chartOptionsHolder.getShowEnvelopeAction().setChecked(true);
    _chartOptionsHolder.getShowStatLineAction().setDefaultWidgetFlags(ToggleAction::CheckBox);
    _chartOptionsHolder.getShowStatLineAction().setChecked(false);
    _chartOptionsHolder.getSortByAxisAction().setDefaultWidgetFlags(OptionAction::ComboBox);
    _chartOptionsHolder.getSortByAxisAction().initialize(QStringList{"X", "Y"}, "X");
    _initDisplayMessageAction.setDefaultWidgetFlags(OptionAction::LineEdit);
    _initDisplayMessageAction.setString("No data available or insufficient data for chart.");

    _chartOptionsHolder.getLowerColorLimitAction().setMaximum(1.0f);
    _chartOptionsHolder.getLowerColorLimitAction().setMinimum(-1.0f);
    _chartOptionsHolder.getLowerColorLimitAction().setSingleStep(0.01f);
    _chartOptionsHolder.getLowerColorLimitAction().setNumberOfDecimals(6);

    _chartOptionsHolder.getUpperColorLimitAction().setMaximum(1.0f);
    _chartOptionsHolder.getUpperColorLimitAction().setMinimum(-1.0f);
    _chartOptionsHolder.getUpperColorLimitAction().setSingleStep(0.01f);
    _chartOptionsHolder.getUpperColorLimitAction().setNumberOfDecimals(6);

    _chartOptionsHolder.getSmoothingWindowAction().setMinimum(2);
    _chartOptionsHolder.getSmoothingWindowAction().setMaximum(1000);
    _chartOptionsHolder.getSmoothingWindowAction().setValue(5);

    _chartOptionsHolder.getSmoothingTypeAction().initialize(
        QStringList{"None", "Moving Average", "Savitzky-Golay", "Gaussian", "Exponential Moving Average",
                    "Cubic Spline", "Linear Interpolation", "Min-Max Sampling", "Running Median"},
        "Moving Average");
    _chartOptionsHolder.getNormalizationTypeAction().initialize(
        QStringList{"None", "Z-Score", "Min-Max", "DecimalScaling"}, "None");
}

inline SettingsAction::DatasetOptionsHolder::DatasetOptionsHolder(SettingsAction &settingsAction)
    : HorizontalGroupAction(&settingsAction, "Dataset Options"), _pointDatasetAction(this, "Point dataset"),
      _dataDimensionXSelectionAction(this, "Data Dimension X Selection"),
      _dataDimensionYSelectionAction(this, "Data Dimension Y Selection"),
      _colorDatasetAction(this, "Color dataset"),
      _colorPointDatasetDimensionAction(this, "Color Point Dataset Dimension") {
    setText("Dataset1 Options");
    setIcon(mv::util::StyledIcon("database"));
    setPopupSizeHint(QSize(300, 0));
    setConfigurationFlag(WidgetAction::ConfigurationFlag::Default);
    addAction(&_pointDatasetAction);
    addAction(&_dataDimensionXSelectionAction);
    addAction(&_dataDimensionYSelectionAction);
    addAction(&_colorDatasetAction);
    addAction(&_colorPointDatasetDimensionAction);
}

inline SettingsAction::ChartOptionsHolder::ChartOptionsHolder(SettingsAction &settingsAction)
    : VerticalGroupAction(&settingsAction, "Chart Options"), _smoothingTypeAction(this, "Smoothing Type"),
      _normalizationTypeAction(this, "Normalization Type"), _smoothingWindowAction(this, "Smoothing Window"),
      _chartTitleAction(this, "Chart Title"),
      _pointDatasetDimensionColorMapAction(this, "Point Dataset Dimension Color Map"),
      _lowerColorLimitAction(this, "Lower Color Limit"), _upperColorLimitAction(this, "Upper Color Limit"),
      _switchAxesAction(this, "Switch Axes"), _sortByAxisAction(this, "Sort By Axis"),
      _showEnvelopeAction(this, "Show Envelope"), _showStatLineAction(this, "Show Stat Line") {
    setText("Dataset1 Options");
    setIcon(mv::util::StyledIcon("database"));
    setPopupSizeHint(QSize(300, 0));
    setConfigurationFlag(WidgetAction::ConfigurationFlag::Default);
    addAction(&_smoothingTypeAction);
    addAction(&_smoothingWindowAction);
    addAction(&_normalizationTypeAction);
    addAction(&_chartTitleAction);
    addAction(&_pointDatasetDimensionColorMapAction);
    addAction(&_upperColorLimitAction);
    addAction(&_lowerColorLimitAction);
    addAction(&_showEnvelopeAction);
    addAction(&_showStatLineAction);
}

void SettingsAction::fromVariantMap(const QVariantMap &variantMap) {
    WidgetAction::fromVariantMap(variantMap);
    _datasetOptionsHolder.getPointDatasetAction().fromParentVariantMap(variantMap);
    _datasetOptionsHolder.getColorDatasetAction().fromParentVariantMap(variantMap);
    _datasetOptionsHolder.getDataDimensionXSelectionAction().fromParentVariantMap(variantMap);
    _datasetOptionsHolder.getDataDimensionYSelectionAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getSmoothingTypeAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getNormalizationTypeAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getSmoothingWindowAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getChartTitleAction().fromParentVariantMap(variantMap);
    _datasetOptionsHolder.getColorPointDatasetDimensionAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getPointDatasetDimensionColorMapAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getSwitchAxesAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getShowEnvelopeAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getShowStatLineAction().fromParentVariantMap(variantMap);
    _chartOptionsHolder.getSortByAxisAction().fromParentVariantMap(variantMap);
    _initDisplayMessageAction.fromParentVariantMap(variantMap);
}

QVariantMap SettingsAction::toVariantMap() const {
    QVariantMap variantMap = WidgetAction::toVariantMap();
    _datasetOptionsHolder.getPointDatasetAction().insertIntoVariantMap(variantMap);
    _datasetOptionsHolder.getColorDatasetAction().insertIntoVariantMap(variantMap);
    _datasetOptionsHolder.getDataDimensionXSelectionAction().insertIntoVariantMap(variantMap);
    _datasetOptionsHolder.getDataDimensionYSelectionAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getSmoothingTypeAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getNormalizationTypeAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getSmoothingWindowAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getChartTitleAction().insertIntoVariantMap(variantMap);
    _datasetOptionsHolder.getColorPointDatasetDimensionAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getPointDatasetDimensionColorMapAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getSwitchAxesAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getShowEnvelopeAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getShowStatLineAction().insertIntoVariantMap(variantMap);
    _chartOptionsHolder.getSortByAxisAction().insertIntoVariantMap(variantMap);
    _initDisplayMessageAction.insertIntoVariantMap(variantMap);

    return variantMap;
}
