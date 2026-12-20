#include "core/NVSet.h"

#include <cmath>

namespace xp::core {

namespace {

// Clamp between a lower and upper bound, inclusive
template <typename T>
constexpr T clamp(T val, T lower, T upper) {
  return std::min(std::max(val, lower), upper);
}

}  // namespace

//////////////////////////////////
// NVSet::Value implementation

// Constructor
NVSet::Value::Value(std::string_view name, EValueType type, size_t id)
    : m_id(id), m_type(type), m_name(name) {
  // Set default values
  // TODO(karl): do we need and want defaults?
  switch (type) {
    case xp::core::NVSet::EValueType::Integer:
      m_resolution = 1;
      m_lower      = 0;
      m_upper      = 100;
      m_value      = 0;
      break;
    case xp::core::NVSet::EValueType::Float:
      m_resolution = 0.01f;
      m_lower      = 0.0f;
      m_upper      = 1.0f;
      m_value      = 0.0f;
      break;
    case xp::core::NVSet::EValueType::Boolean:
      m_value = false;
      break;
    case xp::core::NVSet::EValueType::String:
      m_value = "";
      break;
    default:
      // Unreachable
      XP_ASSERT(false);
  }
}

// Assignments
NVSet::Value& NVSet::Value::operator=(int in) {
  if (m_type == EValueType::Integer) {
    in      = clamp(in, std::get<int>(m_lower), std::get<int>(m_upper));
    m_value = in - in % std::get<int>(m_resolution);
    callListeners();
  }
  return *this;
}

NVSet::Value& NVSet::Value::operator=(float in) {
  if (m_type == EValueType::Float) {
    m_value = clamp(in, std::get<float>(m_lower), std::get<float>(m_upper));
    m_value = in - std::fmodf(in, std::get<float>(m_resolution));
    callListeners();
  }
  return *this;
}

NVSet::Value& NVSet::Value::operator=(bool in) {
  if (m_type == EValueType::Boolean) {
    m_value = in;
    callListeners();
  }
  return *this;
}

NVSet::Value& NVSet::Value::operator=(std::string&& in) {
  if (m_type == EValueType::String) {
    m_value = std::move(in);
    callListeners();
  }
  return *this;
}

// Bounds
void NVSet::Value::setBounds(int lower, int upper) {
  XP_ASSERT(lower <= upper);
  if (m_type == EValueType::Integer) {
    m_lower = lower;
    m_upper = upper;
    (*this) = asInt();
  }
}

void NVSet::Value::setBounds(float lower, float upper) {
  XP_ASSERT(lower <= upper);
  if (m_type == EValueType::Float) {
    m_lower = lower;
    m_upper = upper;
    (*this) = asFloat();
  }
}

// Resolution
void NVSet::Value::setResolution(int resolution) {
  if (m_type == EValueType::Integer) {
    m_resolution = resolution;
    (*this)      = asInt();
  }
}

void NVSet::Value::setResolution(float resolution) {
  if (m_type == EValueType::Float) {
    m_resolution = resolution;
    (*this)      = asFloat();
  }
}

// "Casts"/get
int NVSet::Value::asInt() const {
  if (m_type == EValueType::Integer) {
    return std::get<int>(m_value);
  }
  return -1;
}

float NVSet::Value::asFloat() const {
  if (m_type == EValueType::Float) {
    return std::get<float>(m_value);
  }
  return NAN;
}

bool NVSet::Value::asBool() const {
  if (m_type == EValueType::Boolean) {
    return std::get<bool>(m_value);
  }
  return false;
}

std::string_view NVSet::Value::asString() const {
  if (m_type == EValueType::Integer) {
    const std::string& str = std::get<std::string>(m_value);
    return std::string_view(str);
  }
  return std::string_view();
}

void NVSet::Value::callListeners() const {
  for (const auto& callback : m_listeners) {
    callback(*this);
  }
}

/////////////////////////
// NVSet implementation

NVSet::NVSet(size_t maxSize) : m_maxSize(maxSize) {
  m_values.reserve(maxSize);
}

NVSet::Value& NVSet::operator[](std::string_view name) {
  auto ix = m_keysToIndices.at(name.data());
  return m_values[ix];
}

const NVSet::Value& NVSet::operator[](std::string_view name) const {
  auto ix = m_keysToIndices.at(name.data());
  return m_values[ix];
}

NVSet::Value& NVSet::append(std::string_view name, EValueType type) {
  XP_ASSERT(m_keysToIndices.find(name.data()) == m_keysToIndices.end());
  XP_ASSERT(size() < m_maxSize);

  // Construct value on values store
  size_t id                     = m_values.size();
  auto&  value                  = m_values.emplace_back(name, type, id);
  m_keysToIndices[value.name()] = m_values.size() - 1;

  // Add self as listener, calling own listeners if values change
  value.addListener([this](const Value& v) { callListeners(v); });

  return value;
}

void NVSet::callListeners(const Value& v) const {
  for (const auto& callback : m_listeners) {
    callback(v);
  }
}

}  // namespace xp::core
