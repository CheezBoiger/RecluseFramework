# Recluse Framework
This directory houses the Recluse engine foundation.

## Math tests

Enable `ENABLE_TESTS` in CMake and build the `RecluseFrameworkTest` target. Run
its executable with `--gtest_filter=Math*` to execute the math tests. For example,
with the existing `Local` Visual Studio build directory and Debug configuration:

```powershell
cmake --build Local --config Debug --target RecluseFrameworkTest
.\Local\Test\Debug\RecluseFrameworkTest.exe --gtest_filter=Math*
```

The frustum constructor is unimplemented and `DualQuaternion.hpp` duplicates a
type declared by its included `Quaternion.hpp`, so those APIs are not exercised.
Several other declared APIs,
including 2D ray and circle intersections and the 2x2 and 3x3 matrix inverses,
have no implementation in the current sources.
