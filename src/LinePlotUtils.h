#pragma once

#include <QColor>
#include <QPair>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

#include "LinePlotTypes.h"
#include "PointData/PointData.h"

// Data transformation helpers used before chart payloads are built.
QVector<QPair<float, float>> applyNormalization(const QVector<QPair<float, float>> &data,
                                                NormalizationType type);

QVector<QPair<float, float>> applyMovingAverage(const QVector<QPair<float, float>> &data, int windowSize);
QVector<QPair<float, float>> applySavitzkyGolay(const QVector<QPair<float, float>> &data, int windowSize);
QVector<QPair<float, float>> applyGaussian(const QVector<QPair<float, float>> &data, int windowSize);
QVector<QPair<float, float>> applyExponentialMovingAverage(const QVector<QPair<float, float>> &data,
                                                           float alpha = 0.2f);
QVector<QPair<float, float>> applyRunningMedian(const QVector<QPair<float, float>> &data, int windowSize);
QVector<QPair<float, float>> applyLinearInterpolation(const QVector<QPair<float, float>> &data, int step);
QVector<QPair<float, float>> applyCubicSplineApproximation(const QVector<QPair<float, float>> &data);
QVector<QPair<float, float>> applyMinMaxSampling(const QVector<QPair<float, float>> &data, int windowSize);

// Sort points by the selected axis and preserve point-to-category alignment.
void sortDataAndCategories(const QVector<QPair<float, float>> &rawData,
                           const QVector<QPair<QString, QColor>> &categoryValues,
                           QVector<QPair<float, float>> &sortedData,
                           QVector<QPair<QString, QColor>> &sortedCategories, QString axis = "X");

// Summarize the first and last halves of the normalized series.
QVariantMap calculateStatLine(const QVector<QPair<float, float>> &normalizedData);

// Convert chart points and optional categories to QVariant data for the widget.
QVariantList buildPayload(const QVector<QPair<float, float>> &smoothedData,
                          const QVector<QPair<QString, QColor>> &sortedCategories);

// Prepare the chart data map from extracted coordinates and display settings.
QVariant prepareData(QVector<float> &coordvalues, QVector<QPair<QString, QColor>> &categoryValues,
                     SmoothingType smoothing, int smoothingParam, NormalizationType normalization,
                     const QString &selectedDimensionX, const QString &selectedDimensionY,
                     const QString &titleText, const QString &sortAxisValue);

// Extract coordinates and optional cluster or point-dimension colors.
void extractLinePlotData(const mv::Dataset<Points> &currentDataSet, int dimensionXIndex, int dimensionYIndex,
                         QString colorDatasetID, int colorPointDatasetDimensionIndex,
                         QString colormapSelectedVal, float minValue, float maxValue,
                         QVector<float> &coordvalues, QVector<QPair<QString, QColor>> &categoryValues);
