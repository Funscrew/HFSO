#pragma once

#include <stdexcept>
#include <string>

namespace HFSO::Tests
{
  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void CheckEqual(T l, T r)
  {

    if (l != r) {
      throw std::runtime_error("Values are not equal!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void CheckNotEqual(T l, T r)
  {

    if (l == r) {
      throw std::runtime_error("Values are equal!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void CheckNotNull(T* instance)
  {

    if (instance == nullptr) {
      throw std::runtime_error("Instance is not null!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void CheckNull(T* instance)
  {

    if (instance != nullptr) {
      throw std::runtime_error("Instance is null!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void CheckGreaterThan(T val1, T val2)
  {

    if (val1 <= val2) {
      throw std::runtime_error("val1 is not greater than val2!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void CheckLessThan(T val1, T val2)
  {

    if (val1 >= val2) {
      throw std::runtime_error("val1 is not less than val2!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  inline void CheckTrue(bool value)
  {

    if (!value) {
      throw std::runtime_error("Value is not true!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  inline void CheckFalse(bool value)
  {

    if (value) {
      throw std::runtime_error("Value is not false!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  inline void CheckFail(std::string msg)
  {
    const char* message = msg.data();
    throw std::runtime_error(message);
  }
}
