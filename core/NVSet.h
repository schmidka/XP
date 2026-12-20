#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "core/XP.h"

namespace xp::core {

/////////////////////////
// NVSet
//
// An ordered collection of typed name-value pairs. Numeric types additionally
// have a constrained range.
//
// The purpose of this class is to provide a unified API for any miscellaneous
// configuration options and rotation-specific settings. The goal is a
// collection of named parameters that can be easily shared between the
// simulator and any front-end that needs to access it.
//
// I am not overly enamoroued of how this class turned out. It works for what I
// need it to do but it's got a bunch of kludges and compromises. Writing a more
// principled solution would involve spending time on what's effectively UI
// code, though, and no one wants to do that.

class NVSet {
public:
  // Forward declaration of value class
  class Value;

  // Valid value types
  enum class EValueType { Integer, Float, Boolean, String };

  // Callback functions for listening to value changes
  using Callback = std::function<void(const NVSet::Value&)>;

  // Value union with name and type.
  class Value {
  public:
    // Construct an empty value. Name and type may only be set on construction.
    // They are (currently) immutable after.
    // id must be equal to the Value's index in the set.
    Value(std::string_view name, EValueType type, size_t id);

    // Assign a new value. If the value is not of the type specified then this
    // does nothing.
    Value& operator=(int in);
    Value& operator=(float in);
    Value& operator=(bool in);
    Value& operator=(std::string&& in);

    // Change the bounds. Does nothing if the type does not match. Bounds are
    // inclusive, i.e. if lower = 0 and upper = 2 then 0, 1 and 2 are valid
    // values.
    void setBounds(int lower, int upper);
    void setBounds(float lower, float upper);

    // Change the resolution. Changes step size in GUIs, etc.
    // TODO: logarithmic sliders?
    void setResolution(int resolution);
    void setResolution(float resolution);

    // Set a description of the value. This is intended to be displayed directly
    // in UIs.
    void setDescription(std::string_view description) {
      m_description = description;
    }

    size_t id() const { return m_id; }

    // The "cast" functions do not currently fail when used improperly and
    // instead return some default, vaguely error-like value. This may be
    // revisited.

    // Interpret as int. If the value isn't an integer, returns -1
    int asInt() const;

    // Interpret as float. If the value isn't a float, returns NaN.
    float asFloat() const;

    // Interpret as bool. If the value isn't a bool, returns false, which is
    // very useful.
    bool asBool() const;

    // Interepret as a string. If the value isn't a string, return an empty
    // string view.
    std::string_view asString() const;

    std::pair<int, int> boundsAsInt() const {
      return {std::get<int>(m_lower), std::get<int>(m_upper)};
    }

    std::pair<float, float> boundsAsFloat() const {
      return {std::get<float>(m_lower), std::get<float>(m_upper)};
    }

    float resolutionAsFloat() const { return std::get<float>(m_resolution); }
    int   resolutionAsInt() const { return std::get<int>(m_resolution); }

    // Listen to changes to the value.
    void addListener(Callback callback) { m_listeners.push_back(callback); }

    // Note: actual cast operators are intentionally not implemented. Sorry,
    // no templates for now.

    // Type of value stored
    EValueType type() const { return m_type; }

    // Name of the value
    std::string_view name() const { return m_name; }

    // Description of the value. This is intended to be displayed directly in
    // UIs.
    std::string_view description() const { return m_description; }

  private:
    using Variant = std::variant<int, float, bool, std::string>;

    void callListeners() const;

    size_t                m_id;
    std::vector<Callback> m_listeners;
    EValueType            m_type;
    std::string           m_name;
    std::string           m_description;
    Variant               m_value;
    Variant               m_lower;
    Variant               m_upper;
    Variant               m_resolution;
  };

  // Types
  using Vector        = std::vector<Value>;
  using Map           = std::unordered_map<std::string_view, Vector::size_type>;
  using Iterator      = Vector::iterator;
  using ConstIterator = Vector::const_iterator;

  // NVSets are reference/pointer only singletons. Do not move or copy.
  // TODO: ... but we may need moves for some uses in the future.
  XP_NO_COPY(NVSet)
  XP_NO_MOVE(NVSet)

  virtual ~NVSet() = default;

  // Iterate over values
  Iterator      begin() { return m_values.begin(); }
  Iterator      end() { return m_values.end(); }
  ConstIterator cbegin() const { return m_values.begin(); }
  ConstIterator cend() const { return m_values.end(); }
  ConstIterator begin() const { return cbegin(); }
  ConstIterator end() const { return cend(); }

  size_t size() { return m_values.size(); }

  // Access an underlying value. References are no longer valid if the
  // NVSet is changed.
  Value&       operator[](std::string_view name);
  const Value& operator[](std::string_view name) const;

  // Access a value by its id
  Value&       operator[](size_t id) { return m_values[id]; }
  const Value& operator[](size_t id) const { return m_values[id]; }

  // Add listeners for value changes
  void addListener(Callback callback) { m_listeners.push_back(callback); }

protected:
  // Protect constructor. Only allowed implementations are specific derived
  // sets.

  // Constructor. We limit the maximum number of values that the set may
  // contain. This is purely a hack to avoid references to values getting stale.
  NVSet(size_t maxSize);

  // Append a new value to the set. Name must be unique, and using the same name
  // twice is UB. Intent is to set the bounds and value after and in that order.
  // The name and type CANNOT be changed after appending a value.
  //
  // References are guaranteed valid for the lifetime of the NVSet.
  //
  // Initial values:
  // Integer values are initially 0, with a range of 0 to 100
  // Float values are initially 0.0, with a range of 0 to 1.0
  // Boolean values are initially false.
  // String values are initially empty strings.
  Value& append(std::string_view name, EValueType type);

private:
  // It is important that we have a consistent order for our values, and that
  // they are iterated over in the same order that they are inserted. It is also
  // important that we can look up a value by its name (or some other
  // identifier).
  //
  // Currently the value stores its own immutable name. The key to index mapping
  // uses a string_view to that immutable name as its key type.
  //
  // There are other ways of doing this, but this seems fine for now.
  Vector m_values;
  Map    m_keysToIndices;
  size_t m_maxSize;

  // Listeners
  std::vector<Callback> m_listeners;

  void callListeners(const Value& v) const;
};

}  // namespace xp::core
