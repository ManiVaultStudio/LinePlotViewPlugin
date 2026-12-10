#include "LinePlotViewPlugin.h"
#include "StreamedPointData.h"
#include "../libs/LineChartLib/LineChartWidget.h"
#include "LinePlotUtils.h"
#include <util/Serialization.h>

#include <QApplication>
#include <QDebug>
#include <QHBoxLayout>
#include <QSizePolicy>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>
#include <QVariantMap>
#include <algorithm>
#include <vector>

using namespace mv;

LinePlotViewPlugin::LinePlotViewPlugin(const PluginFactory *factory)
    : ViewPlugin(factory), _settingsAction(*this), _currentDataSet(nullptr) {
    getLearningCenterAction().addVideos(QStringList({"Practitioner", "Developer"}));
}

void LinePlotViewPlugin::init() {
    qApp->setStyleSheet("QToolTip { color: black; background: #ffffe1; border: "
                        "1px solid black; }");
    getWidget().setSizePolicy(QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding));

    auto layout = new QVBoxLayout();
    layout->setContentsMargins(0, 0, 0, 0);

    auto settings = new QHBoxLayout();
    settings->setContentsMargins(0, 0, 0, 0);
    settings->setSpacing(0);
    settings->addWidget(_settingsAction.getDatasetOptionsHolder().createWidget(&getWidget()));
    settings->addWidget(_settingsAction.getChartOptionsHolder().createCollapsedWidget(&getWidget()));
    layout->addLayout(settings);
    _lineChartWidget = new LineChartWidget(&getWidget());
    layout->addWidget(_lineChartWidget, 1);

    getWidget().setLayout(layout);

    // Debounce bursts of action updates so each user change redraws once.
    _dimensionXRangeDebounceTimer.setSingleShot(true);
    _dimensionYRangeDebounceTimer.setSingleShot(true);
    _smoothingTypeDebounceTimer.setSingleShot(true);
    _normalizationTypeDebounceTimer.setSingleShot(true);
    _smoothingWindowDebounceTimer.setSingleShot(true);
    _colorDatasetDebounceTimer.setSingleShot(true);
    _colorPointDatasetDimensionDebounceTimer.setSingleShot(true);
    _colorPointDatasetColorMapDebounceTimer.setSingleShot(true);
    _colorMapRangeDebounceTimer.setSingleShot(true);

    const auto dataChanged = [this]() -> void {
        _isUpdating = true;
        dataConvertChartUpdate();
        _isUpdating = false;
    };

    connect(&_currentDataSet, &Dataset<Points>::dataChanged, this, dataChanged);

    const auto dataMessageChanged = [this](const QString &message) -> void {
        if (_lineChartWidget) {
            _lineChartWidget->setNoDataMessage(message);
        }
    };
    connect(&_settingsAction.getInitDisplayMessageAction(), &StringAction::stringChanged, this,
            dataMessageChanged);

    // Keep dimension selectors, related color datasets, and smoothing limits in
    // sync.
    const auto pointDatasetChanged = [this]() -> void {
        auto dataset = _settingsAction.getDatasetOptionsHolder().getPointDatasetAction().getCurrentDataset();
        if (dataset.isValid()) {

            _currentDataSet = dataset;
            _settingsAction.getDatasetOptionsHolder().getDataDimensionXSelectionAction().setPointsDataset(
                _currentDataSet);
            _settingsAction.getDatasetOptionsHolder().getDataDimensionYSelectionAction().setPointsDataset(
                _currentDataSet);
            if (_currentDataSet->getNumDimensions() >= 2) {
                _settingsAction.getDatasetOptionsHolder()
                    .getDataDimensionXSelectionAction()
                    .setCurrentDimensionIndex(0);
                _settingsAction.getDatasetOptionsHolder()
                    .getDataDimensionYSelectionAction()
                    .setCurrentDimensionIndex(1);
            } else if (_currentDataSet->getNumDimensions() == 1) {
                _settingsAction.getDatasetOptionsHolder()
                    .getDataDimensionXSelectionAction()
                    .setCurrentDimensionIndex(0);
                _settingsAction.getDatasetOptionsHolder()
                    .getDataDimensionYSelectionAction()
                    .setCurrentDimensionIndex(-1);
            } else {
                _settingsAction.getDatasetOptionsHolder()
                    .getDataDimensionXSelectionAction()
                    .setCurrentDimensionIndex(-1);
                _settingsAction.getDatasetOptionsHolder()
                    .getDataDimensionYSelectionAction()
                    .setCurrentDimensionIndex(-1);
            }
            auto children = _currentDataSet->getChildren();
            auto parent = _currentDataSet->getParent();
            Datasets clusterDatasets;
            for (const auto &child : children) {
                if (child->getDataType() == ClusterType || child->getDataType() == PointType) {
                    clusterDatasets.push_back(child);
                }
            }

            if (parent.isValid()) {
                auto others = parent->getChildren();
                for (const auto &other : others) {
                    if (other->getDataType() == ClusterType || other->getDataType() == PointType) {
                        clusterDatasets.push_back(other);
                    }
                }
                clusterDatasets.push_back(parent);
            }

            _settingsAction.getChartOptionsHolder().getSmoothingWindowAction().setMaximum(
                _currentDataSet->getNumPoints() / 2);
            _settingsAction.getChartOptionsHolder().getSmoothingWindowAction().setMinimum(2);
            int lowlimit = 2;
            int highlimit = std::min(static_cast<int>(_currentDataSet->getNumPoints() / 2),
                                     static_cast<int>(_currentDataSet->getNumPoints() * 0.1f));
            _settingsAction.getChartOptionsHolder().getSmoothingWindowAction().setValue(
                std::max(lowlimit, highlimit));

            _settingsAction.getDatasetOptionsHolder().getColorDatasetAction().setDatasets(clusterDatasets);
            if (clusterDatasets.isEmpty()) {
                _settingsAction.getDatasetOptionsHolder().getColorDatasetAction().setCurrentIndex(-1);
            } else {
                _settingsAction.getDatasetOptionsHolder().getColorDatasetAction().setCurrentIndex(0);
            }

        } else {
            _currentDataSet = Dataset<Points>();
            _settingsAction.getDatasetOptionsHolder().getDataDimensionXSelectionAction().setPointsDataset(
                _currentDataSet);
            _settingsAction.getDatasetOptionsHolder().getDataDimensionYSelectionAction().setPointsDataset(
                _currentDataSet);
            _settingsAction.getDatasetOptionsHolder()
                .getDataDimensionXSelectionAction()
                .setCurrentDimensionIndex(-1);
            _settingsAction.getDatasetOptionsHolder()
                .getDataDimensionYSelectionAction()
                .setCurrentDimensionIndex(-1);
            _settingsAction.getDatasetOptionsHolder().getColorDatasetAction().setDatasets({});
        }
        events().notifyDatasetDataChanged(_currentDataSet);
    };
    connect(&_settingsAction.getDatasetOptionsHolder().getPointDatasetAction(),
            &DatasetPickerAction::currentIndexChanged, this, pointDatasetChanged);

    const auto switchAxesChanged = [this]() { updateChartTrigger(); };
    connect(&_settingsAction.getChartOptionsHolder().getSwitchAxesAction(), &ToggleAction::toggled, this,
            switchAxesChanged);

    // These display-only toggles update the widget without rebuilding the data.
    const auto showEnvelopeChanged = [this]() {
        if (_lineChartWidget) {
            _lineChartWidget->setShowEnvelope(
                _settingsAction.getChartOptionsHolder().getShowEnvelopeAction().isChecked());
        }
    };
    connect(&_settingsAction.getChartOptionsHolder().getShowEnvelopeAction(), &ToggleAction::toggled, this,
            showEnvelopeChanged);

    const auto showStatLineChanged = [this]() {
        if (_lineChartWidget) {
            _lineChartWidget->setShowStatLine(
                _settingsAction.getChartOptionsHolder().getShowStatLineAction().isChecked());
        }
    };
    connect(&_settingsAction.getChartOptionsHolder().getShowStatLineAction(), &ToggleAction::toggled, this,
            showStatLineChanged);

    const auto sortAxesChanged = [this]() { updateChartTrigger(); };
    connect(&_settingsAction.getChartOptionsHolder().getSortByAxisAction(),
            &OptionAction::currentIndexChanged, this, sortAxesChanged);

    connect(&_settingsAction.getDatasetOptionsHolder().getColorDatasetAction(),
            &DatasetPickerAction::currentIndexChanged, this,
            [this]() { _colorDatasetDebounceTimer.start(50); });

    connect(&_colorDatasetDebounceTimer, &QTimer::timeout, this, [this]() {
        auto colorDataset =
            _settingsAction.getDatasetOptionsHolder().getColorDatasetAction().getCurrentDataset();
        _settingsAction.getDatasetOptionsHolder()
            .getColorPointDatasetDimensionAction()
            .setCurrentDimensionIndex(-1);
        if (colorDataset.isValid() && colorDataset->getDataType() == PointType) {
            _settingsAction.getDatasetOptionsHolder().getColorPointDatasetDimensionAction().setPointsDataset(
                colorDataset);
            _settingsAction.getDatasetOptionsHolder().getColorPointDatasetDimensionAction().setEnabled(true);
            _settingsAction.getChartOptionsHolder().getPointDatasetDimensionColorMapAction().setEnabled(true);
        } else {
            _settingsAction.getDatasetOptionsHolder().getColorPointDatasetDimensionAction().setPointsDataset(
                Dataset<Points>());
            _settingsAction.getDatasetOptionsHolder().getColorPointDatasetDimensionAction().setDisabled(true);
            _settingsAction.getChartOptionsHolder().getPointDatasetDimensionColorMapAction().setDisabled(
                true);
        }

        updateChartTrigger();
    });

    connect(&_settingsAction.getDatasetOptionsHolder().getColorPointDatasetDimensionAction(),
            &DimensionPickerAction::currentDimensionIndexChanged, this,
            [this]() { _colorPointDatasetDimensionDebounceTimer.start(50); });

    connect(&_colorPointDatasetDimensionDebounceTimer, &QTimer::timeout, this, [this]() {
        _blockColorRangeTrigger = true;
        auto colorDataset =
            _settingsAction.getDatasetOptionsHolder().getColorDatasetAction().getCurrentDataset();
        if (colorDataset.isValid() && colorDataset->getDataType() == PointType) {
            Dataset<Points> colorPointDataset = colorDataset;
            int colorPointDatasetDimensionIndex = _settingsAction.getDatasetOptionsHolder()
                                                      .getColorPointDatasetDimensionAction()
                                                      .getCurrentDimensionIndex();
            if (colorPointDataset.isValid() && colorPointDatasetDimensionIndex >= 0) {
                std::vector<float> colorValues(colorPointDataset->getNumPoints());
                plugin_point_streaming::copyColumn(colorPointDataset, colorValues, colorPointDatasetDimensionIndex);
                if (colorValues.empty()) {
                    _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setMinimum(0);
                    _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setMaximum(0);
                    _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setMinimum(0);
                    _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setMaximum(0);
                    _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setValue(0);
                    _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setValue(0);
                } else {
                    float maxValue = *std::max_element(colorValues.begin(), colorValues.end());
                    float minValue = *std::min_element(colorValues.begin(), colorValues.end());
                    _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setMinimum(minValue);
                    _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setMaximum(maxValue);
                    _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setMinimum(minValue);
                    _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setMaximum(maxValue);
                    _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setValue(maxValue);
                    _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setValue(minValue);
                }
            } else {
                _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setMinimum(0);
                _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setMaximum(0);
                _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setMinimum(0);
                _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setMaximum(0);
                _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().setValue(0);
                _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setValue(0);
            }
        }
        _blockColorRangeTrigger = false;
        updateChartTrigger();
    });

    connect(&_settingsAction.getChartOptionsHolder().getPointDatasetDimensionColorMapAction(),
            &ColorMap1DAction::imageChanged, this,
            [this]() { _colorPointDatasetColorMapDebounceTimer.start(50); });

    connect(&_colorPointDatasetColorMapDebounceTimer, &QTimer::timeout, this,
            [this]() { updateChartTrigger(); });

    connect(&_settingsAction.getChartOptionsHolder().getUpperColorLimitAction(), &DecimalAction::valueChanged,
            this, [this]() { _colorMapRangeDebounceTimer.start(50); });

    connect(&_settingsAction.getChartOptionsHolder().getLowerColorLimitAction(),
            &DecimalAction ::valueChanged, this, [this]() { _colorMapRangeDebounceTimer.start(50); });

    connect(&_colorMapRangeDebounceTimer, &QTimer::timeout, this, [this]() {
        if (_blockColorRangeTrigger) {
            return;
        }
        if (_settingsAction.getChartOptionsHolder().getLowerColorLimitAction().getValue() >
            _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().getValue()) {

            _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().setValue(
                _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().getValue());
            return;
        } else {
            updateChartTrigger();
        }
    });

    connect(&_settingsAction.getDatasetOptionsHolder().getDataDimensionXSelectionAction(),
            &DimensionPickerAction::currentDimensionIndexChanged, this,
            [this]() { _dimensionXRangeDebounceTimer.start(50); });

    connect(&_dimensionXRangeDebounceTimer, &QTimer::timeout, this, [this]() { updateChartTrigger(); });

    connect(&_settingsAction.getDatasetOptionsHolder().getDataDimensionYSelectionAction(),
            &DimensionPickerAction::currentDimensionIndexChanged, this,
            [this]() { _dimensionYRangeDebounceTimer.start(50); });

    connect(&_dimensionYRangeDebounceTimer, &QTimer::timeout, this, [this]() { updateChartTrigger(); });

    connect(&_settingsAction.getChartOptionsHolder().getNormalizationTypeAction(),
            &OptionAction::currentIndexChanged, this,
            [this]() { _normalizationTypeDebounceTimer.start(50); });

    connect(&_normalizationTypeDebounceTimer, &QTimer::timeout, this, [this]() { updateChartTrigger(); });

    connect(&_settingsAction.getChartOptionsHolder().getSmoothingTypeAction(),
            &OptionAction::currentIndexChanged, this, [this]() { _smoothingTypeDebounceTimer.start(50); });

    connect(&_smoothingTypeDebounceTimer, &QTimer::timeout, this, [this]() { updateChartTrigger(); });

    connect(&_settingsAction.getChartOptionsHolder().getSmoothingWindowAction(),
            &IntegralAction::valueChanged, this, [this]() { _smoothingWindowDebounceTimer.start(50); });

    connect(&_smoothingWindowDebounceTimer, &QTimer::timeout, this, [this]() { updateChartTrigger(); });
}

void LinePlotViewPlugin::updateChartTrigger() {
    if (_isUpdating)
        return;

    _isUpdating = true;
    dataConvertChartUpdate();
    _isUpdating = false;
}

void LinePlotViewPlugin::loadData(const mv::Datasets &datasets) {
    if (datasets.isEmpty())
        return;

    if (!datasets.first().isValid()) {
        _settingsAction.getDatasetOptionsHolder().getPointDatasetAction().setCurrentIndex(-1);
        qCritical() << "LinePlotViewPlugin::loadData: Invalid dataset provided";
        return;
    }

    _settingsAction.getDatasetOptionsHolder().getPointDatasetAction().setCurrentDataset(datasets.first());
}

void LinePlotViewPlugin::dataConvertChartUpdate() {
    QVariant root;
    if (!_currentDataSet.isValid()) {
        qWarning() << "LinePlotViewPlugin::convertDataAndUpdateChart: No valid "
                      "dataset to convert";
    } else {

        const auto numDimensions = _currentDataSet->getNumDimensions();
        const auto dimensionNames = _currentDataSet->getDimensionNames();

        auto selectedDimensionX = _settingsAction.getDatasetOptionsHolder()
                                      .getDataDimensionXSelectionAction()
                                      .getCurrentDimensionName();
        auto selectedDimensionY = _settingsAction.getDatasetOptionsHolder()
                                      .getDataDimensionYSelectionAction()
                                      .getCurrentDimensionName();

        int dimensionXIndex = -1;
        int dimensionYIndex = -1;
        if (selectedDimensionX.isEmpty() || selectedDimensionY.isEmpty()) {
            return;
        }
        for (int i = 0; i < numDimensions; ++i) {
            if (dimensionNames[i] == selectedDimensionX) {
                dimensionXIndex = i;
            }
            if (dimensionNames[i] == selectedDimensionY) {
                dimensionYIndex = i;
            }
        }

        if (dimensionXIndex == -1 || dimensionYIndex == -1) {
            qCritical() << "LinePlotViewPlugin::convertDataAndUpdateChart: Selected "
                           "dimensions not found in dataset";
            return;
        }

        QVector<float> coordvalues;
        QVector<QPair<QString, QColor>> categoryValues;

        const Dataset colorDataset =
            _settingsAction.getDatasetOptionsHolder().getColorDatasetAction().getCurrentDataset();
        QString colorDatasetID;
        int colorPointDatasetDimensionIndex = -1;
        QString colormapselectedVal;
        float lowerColorLimit = _settingsAction.getChartOptionsHolder().getLowerColorLimitAction().getValue();
        float upperColorLimit = _settingsAction.getChartOptionsHolder().getUpperColorLimitAction().getValue();

        // Coloring is optional; an empty color dataset leaves points unclassified.
        if (colorDataset.isValid()) {
            colorDatasetID = colorDataset->getId();
        }
        if (colorDataset.isValid() && colorDataset->getDataType() == PointType) {
            colorPointDatasetDimensionIndex = _settingsAction.getDatasetOptionsHolder()
                                                  .getColorPointDatasetDimensionAction()
                                                  .getCurrentDimensionIndex();
            colormapselectedVal = _settingsAction.getChartOptionsHolder()
                                      .getPointDatasetDimensionColorMapAction()
                                      .getColorMap();
        }

        extractLinePlotData(_currentDataSet, dimensionXIndex, dimensionYIndex, colorDatasetID,
                            colorPointDatasetDimensionIndex, colormapselectedVal, lowerColorLimit,
                            upperColorLimit, coordvalues, categoryValues);

        if (_settingsAction.getChartOptionsHolder().getSwitchAxesAction().isChecked()) {
            for (int i = 0; i + 1 < coordvalues.size(); i += 2) {
                std::swap(coordvalues[i], coordvalues[i + 1]);
            }
            std::swap(selectedDimensionX, selectedDimensionY);
        }

        SmoothingType smoothing = SmoothingType::None;
        const QString smoothingText =
            _settingsAction.getChartOptionsHolder().getSmoothingTypeAction().getCurrentText();
        if (smoothingText == "None") {
            smoothing = SmoothingType::None;
        } else if (smoothingText == "Moving Average") {
            smoothing = SmoothingType::MovingAverage;
        } else if (smoothingText == "Savitzky-Golay") {
            smoothing = SmoothingType::SavitzkyGolay;
        } else if (smoothingText == "Gaussian") {
            smoothing = SmoothingType::Gaussian;
        } else if (smoothingText == "Exponential Moving Average") {
            smoothing = SmoothingType::ExponentialMovingAverage;
        } else if (smoothingText == "Cubic Spline") {
            smoothing = SmoothingType::CubicSpline;
        } else if (smoothingText == "Linear Interpolation") {
            smoothing = SmoothingType::LinearInterpolation;
        } else if (smoothingText == "Min-Max Sampling") {
            smoothing = SmoothingType::MinMaxSampling;
        } else if (smoothingText == "Running Median") {
            smoothing = SmoothingType::RunningMedian;
        } else {
            qCritical() << "LinePlotViewPlugin::convertDataAndUpdateChart: Unknown "
                           "smoothing type, defaulting to None";
            smoothing = SmoothingType::None;
        }

        int windowSize = _settingsAction.getChartOptionsHolder().getSmoothingWindowAction().getValue();
        NormalizationType normalization = NormalizationType::None;
        const QString normalizationText =
            _settingsAction.getChartOptionsHolder().getNormalizationTypeAction().getCurrentText();
        if (normalizationText == "None") {
            normalization = NormalizationType::None;
        } else if (normalizationText == "Z-Score") {
            normalization = NormalizationType::ZScore;
        } else if (normalizationText == "Min-Max") {
            normalization = NormalizationType::MinMax;
        } else if (normalizationText == "DecimalScaling") {
            normalization = NormalizationType::DecimalScaling;
        } else {
            qCritical() << "LinePlotViewPlugin::convertDataAndUpdateChart: Unknown "
                           "normalization type, defaulting to None";
            normalization = NormalizationType::None;
        }

        QString titleText = _settingsAction.getChartOptionsHolder().getChartTitleAction().getString();
        QString sortAxisValue =
            _settingsAction.getChartOptionsHolder().getSortByAxisAction().getCurrentText();

        root = ::prepareData(coordvalues, categoryValues, smoothing, windowSize, normalization,
                             selectedDimensionX, selectedDimensionY, titleText, sortAxisValue);
    }

    _lineChartWidget->setData(root.toMap());
}

// =============================================================================
// Plugin Factory
// =============================================================================

LinePlotViewPluginFactory::LinePlotViewPluginFactory() {
    setIconByName("chart-line");

    getPluginMetadata().setDescription("Line plot view plugin");
    getPluginMetadata().setSummary("Plots selected numeric dimensions from a point dataset.");
    getPluginMetadata().setCopyrightHolder({"BioVault (Biomedical Visual Analytics Unit LUMC - TU Delft)"});
    getPluginMetadata().setAuthors({});
    getPluginMetadata().setOrganizations(
        {{"LUMC", "Leiden University Medical Center", "https://www.lumc.nl/en/"},
         {"TU Delft", "Delft university of technology", "https://www.tudelft.nl/"}});
    getPluginMetadata().setLicenseText("This plugin is distributed under the [LGPL "
                                       "v3.0](https://www.gnu.org/licenses/lgpl-3.0.en.html) license.");
}

ViewPlugin *LinePlotViewPluginFactory::produce() { return new LinePlotViewPlugin(this); }

mv::DataTypes LinePlotViewPluginFactory::supportedDataTypes() const {
    DataTypes supportedTypes;
    supportedTypes.append(PointType);
    return supportedTypes;
}

mv::gui::PluginTriggerActions LinePlotViewPluginFactory::getPluginTriggerActions(const mv::Datasets &) const {
    PluginTriggerActions pluginTriggerActions;

    return pluginTriggerActions;
}

void LinePlotViewPlugin::fromVariantMap(const QVariantMap &variantMap) {
    ViewPlugin::fromVariantMap(variantMap);
    mv::util::variantMapMustContain(variantMap, "LinePlotViewPlugin:Settings");
    _settingsAction.fromVariantMap(variantMap["LinePlotViewPlugin:Settings"].toMap());
}

QVariantMap LinePlotViewPlugin::toVariantMap() const {
    QVariantMap variantMap = ViewPlugin::toVariantMap();

    _settingsAction.insertIntoVariantMap(variantMap);
    return variantMap;
}
