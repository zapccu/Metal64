
This project is emulating 64 bit floating point real and complex numbers in Metal.

The interface for running Metal compute kernels from Swift (formerly `MetalCompute` in this package)
has moved to its own package: [MetalCompute](https://github.com/zapccu/MetalCompute).
`Float2` and `Complex2` can be passed to it directly.


# Xcode requirements and settings

The Float2 and Complex2 implementation in Swift is using the SIMD module.
The package "swift-numerics" must be added as a dependency.

The option **Math Mode** under *Metal Compiler - Build Options* must be set to **safe** to ensure
IEEE conformity of floating point numbers.

The option **Relax IEEE Compliance** under *Apple Clang - Code Generation* must be set to **No**.

# Metal64
## Swift Part
### Construct 64 bit floating point numbers (Float2)

The Swift datatype **Float2** is an alias for the `SIMD2<Float32>` datatype. The following constructors are available:

```swift
Float2()  
Float2(Double)  
Float2(Float)  
```

The assignment of literal numeric values is supported:

```swift
let myFlt2: Float2 = 2.0
```

### Convert f64 floating point numbers to Double

The datatypes Double and Array<Double> are extended by methods to convert f64 values and arrays returned by a Metal compute kernel into Double.

```swift
let myDbl: Double = Double(myFlt2Value)
```

Converting an array:

```swift
let myDblArray: [Double] = myFlt2Array.asDouble
```
### Construct 64 bit complex numbers (Complex2)

The Swift datatype **Complex2** is an alias for the `SIMD4<Float32>` datatype. The following constructors are available:

```swift
Complex2()                  // 0  
Complex2(Double)            // Init real part. Imaginary part is set to 0  
Complex2(Double, Double)    // Init real and imaginary part  
Complex2(ComplexDouble)  
Complex2(Float2)  
Complex2(Int)  
```

The assignment of literal numeric values is supported:

```swift
let myCplx2: Complex2 = 2.0
```

### Convert c64 complex numbers to ComplexDouble
The datatypes Complex<Double> (ComplexDouble) and Array<ComplexDouble> are extended by methods to convert c64 values and arrays returned by a Metal compute kernel into ComplexDouble.

```swift
let myCplx: ComplexDouble = ComplexDouble(myCplx2Value)
```

Converting an array:
```swift
let myCplxArray: [ComplexDouble] = myFlt4Array.asDouble
```

## Metal part
### 64 bit real floating point numbers

The class f64 is used to define 64 bit real floating point variables in Metal. A 64 bit floating point number is internally stored as
a float2 vector element *v* in a f64 object. *v.x* contains the hi part of a 64 bit floating point number while *v.y* stores the lo part.
The metal source files must include "f64.h":

`#include "f64.h"`

**Warning**: f64.h is setting the following compiler options, starting from the line with the #include statement:

```cpp
#pragma METAL fp math_mode(safe) // safe IEEE floating point mode
#pragma METAL fp contract(off)   // no FMA contraction
```

#### Constructors

```cpp
f64()  
f64(float)  
f64(float2)  
f64(float, float)    // Build a f64 value from hi and lo part  
```

#### Initialize by assigning literal values

Assign a float value to a f64 variable:

```cpp
f64 x = 2.0;
```

#### Accessing / converting f64 objects

```cpp
f64 value = 2.0;
float2 flt2val = value.v;
float fltval = flt(value);   // Conversion to 32 bit floating point. Loosing precision!
```

#### Operators

The mathematical operators +, -, \*, / are overloaded to support any combination of f64 and float operands.
The unary operator - negates a f64 value.
The inplace operators +=, -=, \*=, /= are overloaded to support f64 and float operands on the right hand side.
The comparison operators ==, !=, \<, \>, \<=, \>= are only supporting f64 operands.

#### Mathematical functions

| Function       | Result |
|----------------|--------|
| floor(f64 x)   | Floor function |
| round(f64 x)   | Round value |
| fmod(f64 x,f64 y)| Modulo division, floor based: result has the sign of y (like Python %, unlike C fmod) |
| sqr(f64 x)     | Square x \* x |
| sqrt(f64 x)    | Square root |
| pow(f64 x,int y) | Power x ^ y |
| pow(f64 x,f64 y) | Power x ^ y, for x > 0 |      
| exp(f64 x)     | Exponential |
| log(f64 x)     | Natural logarithm |
| sin(f64 x)     | Sine |
| cos(f64 x)     | Cosine |
| tan(f64 x)     | Tangent |
| asin(f64 x)    | Arc sine |
| acos(f64 x)    | Arc cosine |
| atan(f64 x)    | Arc tangent |
| atan2(f64 y,f64 x) | Arc tangent 2, result in [-pi, pi] |

#### Accuracy

exp, log, pow, sin, cos, tan, asin, acos, atan and atan2 are computed with argument reduction and polynomials.
Maximum errors measured with the CPU tests (f64 has ~48 bit, i.e. ~3.6e-15 relative precision):

| Function | Range | Max. error |
|----------|-------|------------|
| exp | -70 ... 88 | 5e-15 relative |
| log | e^-80 ... e^80 | 2e-14 relative |
| pow(x, 2.5) | 0.1 ... 10 | 5e-14 relative |
| sin, cos | -1e12 ... 1e12 | 5e-15 absolute |
| tan | -1.5 ... 1.5 | 2.5e-14 relative |
| atan | full range | 1.2e-14 relative |
| atan2 | full range | 2.5e-14 absolute |
| asin, acos | -1 ... 1 | 2.5e-14 absolute, 4e-14 relative near 0 (asin) and 1 (acos) |

#### Limitations
* exp(x) returns inf for x > 127 ln(2) and 0 for x < -126 ln(2). Below x = -70 the low part becomes
  denormal and precision drops towards float precision.
* For |x| > 1.6e6 sin, cos and tan use a slightly slower argument reduction (k as f64 integer, 4 part pi/2).
  Tested up to |x| = 1e12. k is exact up to 2^48 (|x| about 4e14); beyond, the f64 input itself is coarser than pi.

#### Other functions

* isZero(f64 x) - Check if value is zero
* notZero(f64 x) - Check if value is not zero
* sign(f64 x) - Return sign of value: -1, 0, 1
- isnan(f64 x) - Check if value is NaN

#### Constants

| Constant   | Value      |
|------------|------------|
| F64_PI     | pi         |
| F64_1_PI   | 1 / pi     |
| F64_PI_2   | pi / 2     |
| F64_2_PI   | pi \* 2    |
| F64_PI_180 | pi / 180   |
| F64_LOG2   | log(2)     |
| F64_1_LOG2 | 1 / log(2) |
| F64_E      | e          |
| F64_1_E    | 1 / e      |
| F64_1_3    | 1 / 3      |
| F64\_NAN |  NAN|


### 64 bit complex floating point numbers

The class c64 is used to define 64 bit complex floating point variables in Metal. A 64 bit complex floating point number is internally stored as
a float4 vector element "v" in a c64 object. The metal source files must include "c64.h" (includes "f64.h" implicitly):

`#include "c64.h"`

#### Constructors

```cpp
c64()  
c64(float)
c64(float, float) 
c64(float2)  
c64(float2, float2)  
c64(f64)  
c64(f64, f64)  
c64(float4)  
```

#### Initialize by assigning literal values

```cpp
c64 x = 2.0;
```

```cpp
c64 x = f64(3.0);
```

#### Accessing / converting c64 objects

```cpp
c64 complexvalue = c64(2.0, 3.0);
 
f64 realpart = complexvalue.real();  
f64 imagpart = complexvalue.imaginary();  

float2 real_part = complexvalue.v.xy  
float2 imag_part = complexvalue.v.zw

float4 flt4value = complexvalue.v  
```

#### Operators

The mathematical operators +, -, \*, / are overloaded to support any combination of c64 with f64 and float operands.
The unary operator - negates a c64 value.
The comparison operators ==, != are only supporting c64 operands.

#### Mathematical functions

| Function     | Result |
|--------------|--------|
| sqr(c64)     | Square |
| sqrt(c64)    | Square root |
| exp(c64)     | Exponential function |
| norm(c64)    | real \* real + imag \* imag |
| abs(c64)     | sqrt(norm(c64)) |
| arg(c64)     | Argument |

#### Other functions

* isZero(c64) - Check if value is zero
* notZero(c64) - Check if value is not zero
- isnan(c64) - Check if value is NAN
* c64.real() - Return real part
* c64.imaginary() - Return imag part

### 32 bit floating point numbers with additional integer exponent

This feature is experimental!

A floatexp number consists of a 32 bit float number as mantissa and a 32 bit int number as exponent. The metal source file must include "floatexp.h":

```cpp
#include "floatexp.h"
```

#### Constructors

```cpp
floatexp()
floatexp(float)
floatexp(float, int)
```

#### Overloaded operators

The following operators are overloaded: +, -, \*, /, ==, <, >. Both operands must be of type floatexp.

#### Functions

| Column 1 | Column 2 |
| --- | --- |
| flt(floatexp x) |  Convert floatexp value to float |
| flt64(floatexp x) | Convert floatexp value to f64 |
| sqrt(floatexp x) | Square root |
#### Example

```cpp
floatexp x1 = floatexp(3.5);
float x2 = flt(x1);
f64 x3 = flt64(x1);
```


### 64 bit floating point numbers with additional integer exponent

This feature is experimental!

A f64exp number consists of  a f64 number as mantissa and an int number as exponent. The metal source file must include "f64exp.h":

```cpp
#include "f64exp.h"
```

#### Constructors

```cpp
f64exp()
f64exp(float)
f64exp(f64, int)
```

#### Overloaded operators

The following operators are overloaded: +, -, \*, /, ==, <, >. Both operands must be of type f64exp.
#### Example

```cpp
f64exp x1 = f64exp(3.5);
f64 x2 = flt64(x1);
```

# Tests

The folder *CPUTests* contains regression tests for the Metal headers. The headers are compiled
unchanged with clang against a small float32 emulation of the Metal types (*CPUTests/metal_stdlib*)
and the results are compared with long double reference values. No GPU or Xcode is needed:

`CPUTests/run.sh`

The emulation uses IEEE float32 arithmetic without FMA contraction, like Metal with math mode *Safe*.
