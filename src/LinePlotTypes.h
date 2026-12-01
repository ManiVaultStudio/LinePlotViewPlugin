#pragma once

/** Transform applied to chart coordinates before smoothing. */
enum class NormalizationType {
    None,
    ZScore,        // Center each axis at its mean and scale by standard deviation.
    MinMax,        // Scale each axis to the unit interval.
    DecimalScaling // Divide each axis by a power of ten.
};

/** Smoothing or downsampling operation applied to the normalized series. */
enum class SmoothingType {
    None,
    MovingAverage,
    SavitzkyGolay,
    Gaussian,
    ExponentialMovingAverage,
    CubicSpline,
    LinearInterpolation,
    MinMaxSampling,
    RunningMedian
};
