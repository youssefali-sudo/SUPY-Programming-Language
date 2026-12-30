#pragma once
#include <cmath>
#include <optional>
namespace supy::stdlib::units {
inline std::optional<double> celsius_to_fahrenheit(double c) { if(!std::isfinite(c))return std::nullopt; return c*9.0/5.0+32.0; }
inline std::optional<double> fahrenheit_to_celsius(double f) { if(!std::isfinite(f))return std::nullopt; return (f-32.0)*5.0/9.0; }
inline std::optional<double> km_to_miles(double km) { if(!std::isfinite(km))return std::nullopt; return km*0.621371192237334; }
inline std::optional<double> miles_to_km(double miles) { if(!std::isfinite(miles))return std::nullopt; return miles/0.621371192237334; }
inline std::optional<double> degrees_to_radians(double d) { if(!std::isfinite(d))return std::nullopt; return d*0.017453292519943295; }
inline std::optional<double> radians_to_degrees(double r) { if(!std::isfinite(r))return std::nullopt; return r*57.29577951308232; }
}
