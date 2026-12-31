![vstabiliser_web_logo](./static/vstabiliser_web_logo.png)



# **VStabiliser C++ library**

**v2.6.3**



# Table of contents

- [Overview](#overview)
- [Versions](#versions)
- [Library files](#library-files)
- [VStabiliser class description](#vstabiliser-class-description)
  - [VStabiliser class declaration](#vstabiliser-class-declaration)
  - [getVersion method](#getversion-method)
  - [initVStabiliser method](#initvstabiliser-method)
  - [setParam method](#setparam-method)
  - [getParam method](#getparam-method)
  - [getParams method](#getparams-method)
  - [executeCommand method](#executecommand-method)
  - [stabilise method](#stabilise-method)
  - [getOffsets method](#getoffsets-method)
  - [encodeSetParamCommand method](#encodesetparamcommand-method)
  - [encodeCommand method](#encodecommand-method)
  - [decodeCommand method](#decodecommand-method)
  - [decodeAndExecuteCommand method](#decodeandexecutecommand-method)
- [Data structures](#data-structures)
  - [VStabiliserCommand enum](#vstabilisercommand-enum)
  - [VStabiliserParam enum](#vstabiliserparam-enum)
  - [VStabiliserParamsMask struct](#vstabiliserparamsmask-struct)
- [VStabiliserParams class description](#vstabiliserparams-class-description)
  - [VStabiliserParams class declaration](#vstabiliserparams-class-declaration)
  - [Serialize params](#serialize-params)
  - [Deserialize params](#deserialize-params)
  - [Read params from JSON file and write to JSON file](#read-params-from-json-file-and-write-to-json-file)
- [Build and connect to your project](#build-and-connect-to-your-project)
  - [Build stand alone](#build-stand-alone)
  - [CMake options](#cmake-options)
  - [Connect to your project](#connect-to-your-project)
- [Portability](#portability)
- [How to make custom implementation](#how-to-make-custom-implementation)
- [Example](#example)



# Overview

The **VStabiliser** library is the common interface of video stabilisers. A video stabiliser is a class which removes the unwanted motion of a camera from a video: it calculates the motion of the image between the video frames and moves the image of every video frame in the opposite direction. It inherits the **VStabiliser** class, and a program uses all video stabilisers with the same methods, commands and parameters: a program which works with one video stabiliser works with another one. The **VStabiliser** class has no stabilisation algorithm. The library also encodes commands and parameters into data and decodes them, for example to control a video stabiliser from another computer, and reads and writes the parameters in the JSON format. The file **VStabiliser.h** declares the **VStabiliser** class, the enumerations [VStabiliserCommand](#vstabilisercommand-enum) (IDs of the commands) and [VStabiliserParam](#vstabiliserparam-enum) (IDs of the parameters), the class [VStabiliserParams](#vstabiliserparams-class-description) (values of all parameters) and the structure [VStabiliserParamsMask](#vstabiliserparamsmask-struct). The library uses the C++17 standard and depends on the libraries [Frame](https://rapidpixel.constantrobotics.com/docs/Service/Frame.html) (video frames) and [ConfigReader](https://rapidpixel.constantrobotics.com/docs/Service/ConfigReader.html) (parameters in the JSON format). It is built with CMake for Linux (GCC and Clang) and for Windows (MSVC) and needs no other software in the operating system.

**VStabiliser** is general-purpose software: it is not tied to any sector or application, and the developer of a program decides what the program does with it.



# Versions

**Table 1** - Library versions.

| Version | Release date | What's new                                                   |
| ------- | ------------ | ------------------------------------------------------------ |
| 1.0.0   | 18.05.2023   | First version.                                               |
| 2.0.0   | 11.07.2023   | - Added VStabiliserParams class to keep library parameters.<br />- Added method to encode/decode commands.<br />- Added test application.<br />- Repository made public. |
| 2.0.1   | 12.07.2023   | - Fixed typo in VStabiliserParams<br />- Updated test application. |
| 2.1.0   | 30.07.2023   | - Switched from radians to radians in params.                |
| 2.2.0   | 24.07.2023   | - Updated encode(...) and decode(...) methods of VStabiliserParams.<br />- Added decodeAndExecuteCommand(...) method.<br />- Added example of video stabiliser implementation. |
| 2.3.0   | 26.09.2023   | - Signature of getParams(...) method changed.                |
| 2.3.1   | 13.11.2023   | - Frame class updated.                                       |
| 2.4.1   | 14.12.2023   | - Virtual destructor added.<br />- Frame class updated.      |
| 2.4.2   | 04.01.2024   | - Repository files updated.                                  |
| 2.4.3   | 25.03.2024   | - Frame class updated.<br />- ConfigReader class updated.<br />- Documentation updated. |
| 2.4.4   | 25.07.2024   | - CMake structure updated.                                   |
| 2.5.0   | 29.09.2024   | - Add new HOLD_MSEC action command.<br/>- Change signature of encodeCommand(...) method and executeCommand(...) method. |
| 2.6.0   | 16.04.2025   | - Add new parameters.                                        |
| 2.6.1   | 19.10.2026   | - Git submodules removed: the Frame and ConfigReader libraries are expected in the folders next to the library repository (stand alone build) or must be added by the parent project.<br />- Serialization of VStabiliserParams and of the commands rewritten (the encoded data is the same).<br />- decode(...) of VStabiliserParams changes the object only if the whole data is valid.<br />- decodeCommand(...) checks the exact size of the command (11 bytes), the range of the command and param IDs and returns -1 for a SET_PARAM command of a wrong size (it returned 0).<br />- encode(...), decode(...), encodeCommand(...), encodeSetParamCommand(...) and decodeCommand(...) reject nullptr; encode(...) sets size to 0 if params are not encoded.<br />- Protected default, copy and move special member functions added to VStabiliser class.<br />- Example: implements all methods of the interface (initVStabiliser(...) had a different signature), is thread-safe and validates values.<br />- Test application rewritten: deterministic, leaves no files, returns non-zero code on errors.<br />- Compiler warnings and hardening options added to the CMake files.<br />- Documentation updated. |
| 2.6.2   | 21.11.2026   | - CMake: hardening flags are checked with -Werror, the build with Clang 15 for AArch64 has no warnings. |
| 2.6.3   | 10.12.2026   | - No warning of GCC 9 (-Wconversion): the bit of the parameters mask is set with an explicit conversion; the behavior is unchanged. |



# Library files

The library is a CMake project. The files of the repository:

```xml
CMakeLists.txt ----------------------- Main CMake file of the repository.
README.md ---------------------------- Documentation of the library.
.clang-tidy -------------------------- Configuration of the static analysis.
.gitignore --------------------------- List of files which are not stored in the repository.
src ---------------------------------- Source code of the library.
    CMakeLists.txt ------------------- CMake file of the library.
    VStabiliser.h -------------------- Header file with the interface class and the data structures.
    VStabiliser.cpp ------------------ Source code file of the library.
    VStabiliserVersion.h ------------- Header file with the version of the library.
    VStabiliserVersion.h.in ---------- File for CMake to generate the version header file.
test --------------------------------- Test application.
    CMakeLists.txt ------------------- CMake file of the test application.
    main.cpp ------------------------- Source code file of the test application.
    fuzz ----------------------------- Fuzz targets.
        CMakeLists.txt --------------- CMake file of the fuzz targets.
        FuzzDecode.cpp --------------- Fuzz target of the VStabiliserParams::decode(...) method.
        FuzzDecodeCommand.cpp -------- Fuzz target of the VStabiliser::decodeCommand(...) method.
example ------------------------------ Example of a video stabiliser and of its usage.
    CMakeLists.txt ------------------- CMake file of the example.
    CustomVStabiliser.h -------------- Header file of the example of a video stabiliser.
    CustomVStabiliser.cpp ------------ Source code file of the example of a video stabiliser.
    CustomVStabiliserVersion.h ------- Header file with the version of the example.
    CustomVStabiliserVersion.h.in ---- File for CMake to generate the version header file.
    main.cpp ------------------------- Source code file of the program which uses the video stabiliser.
static ------------------------------- Images of the documentation.
    vstabiliser_web_logo.png --------- Image at the beginning of this document.
```



# VStabiliser class description



## VStabiliser class declaration

The **VStabiliser** class is declared in the **VStabiliser.h** file in the namespace **rapidpixel**. It is an abstract class without data: a program makes an object of a class which inherits it (see [How to make custom implementation](#how-to-make-custom-implementation)). The static methods can be called from any thread and do not wait. The other methods are defined by the video stabiliser: the methods **setParam(...)**, **getParam(...)**, **getParams(...)**, **executeCommand(...)**, **getOffsets(...)** and **decodeAndExecuteCommand(...)** must be safe for calls from several threads, and how long a method can wait depends on the video stabiliser. Class declaration:

```cpp
class VStabiliser
{
public:

    /// Destructor.
    virtual ~VStabiliser() = default;

    /// Get the version of the library.
    [[nodiscard]] static std::string getVersion();

    /// Initialize the video stabiliser with a set of params.
    [[nodiscard]] virtual bool initVStabiliser(
            const VStabiliserParams& params) = 0;

    /// Set the value of a param.
    [[nodiscard]] virtual bool setParam(VStabiliserParam id, float value) = 0;

    /// Get the value of a param.
    [[nodiscard]] virtual float getParam(VStabiliserParam id) = 0;

    /// Get all params.
    virtual void getParams(VStabiliserParams& params) = 0;

    /// Execute a command.
    [[nodiscard]] virtual bool executeCommand(
            VStabiliserCommand id, float value = 0.0f) = 0;

    /// Stabilise a video frame.
    [[nodiscard]] virtual bool stabilise(Frame& src, Frame& dst) = 0;

    /// Get the offsets which the video stabiliser applied to the last processed
    /// video frame.
    virtual void getOffsets(float& dX, float& dY, float& dA) = 0;

    /// Encode a command which sets a param.
    static void encodeSetParamCommand(
            uint8_t* data, int32_t& size, VStabiliserParam id, float value);

    /// Encode a command.
    static void encodeCommand(
            uint8_t* data, int32_t& size, VStabiliserCommand id,
            float value = 0.0f);

    /// Decode a command encoded by encodeCommand(...) or
    /// encodeSetParamCommand(...) method.
    [[nodiscard]] static int32_t decodeCommand(
            uint8_t* data, int32_t size, VStabiliserParam& paramId,
            VStabiliserCommand& commandId, float& value);

    /// Decode a command and execute it: a command is executed as
    /// executeCommand(...) does, a param is set as setParam(...) does.
    [[nodiscard]] virtual bool decodeAndExecuteCommand(
            uint8_t* data, int32_t size) = 0;

protected:

    /// Default constructor.
    VStabiliser() = default;

    /// Copy constructor.
    VStabiliser(const VStabiliser&) = default;

    /// Move constructor.
    VStabiliser(VStabiliser&&) noexcept = default;

    /// Copy assignment operator.
    VStabiliser& operator=(const VStabiliser&) & = default;

    /// Move assignment operator.
    VStabiliser& operator=(VStabiliser&&) & noexcept = default;
};
```



## getVersion method

The **getVersion()** method returns the version of the library. The method is static: it is called without an object of the class, from any thread. A video stabiliser can have a method **getVersion()** of its own for its own version. Method declaration:

```cpp
[[nodiscard]] static std::string getVersion();
```

**Returns:** string of the version in the form "MAJOR.MINOR.PATCH".

Example:

```cpp
std::cout << "VStabiliser version: " << rapidpixel::VStabiliser::getVersion()
          << std::endl;
```

Console output:

```bash
VStabiliser version: 2.6.3
```



## initVStabiliser method

The **initVStabiliser(...)** method initializes the video stabiliser with a set of parameters. The video stabiliser copies the values. A program calls the method before the [stabilise(...)](#stabilise-method) method. Method declaration:

```cpp
[[nodiscard]] virtual bool initVStabiliser(
        const VStabiliserParams& params) = 0;
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| params    | Parameters of the video stabiliser ([VStabiliserParams](#vstabiliserparams-class-description) class). The video stabiliser checks their values. |

**Returns:** TRUE if the video stabiliser is initialized or FALSE if not.



## setParam method

The **setParam(...)** method sets the value of a parameter. A video stabiliser defines the method in such a way that it can be called from any thread. Method declaration:

```cpp
[[nodiscard]] virtual bool setParam(VStabiliserParam id, float value) = 0;
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| id        | ID of the parameter according to [VStabiliserParam](#vstabiliserparam-enum) enum. |
| value     | Value of the parameter. The valid values depend on the parameter (see [VStabiliserParam](#vstabiliserparam-enum) enum) and on the video stabiliser. The video stabiliser checks the value before use: it can be NaN, infinity or outside the range of the parameter. |

**Returns:** TRUE if the parameter is set or FALSE if not (the value is not valid or the video stabiliser does not support the parameter).



## getParam method

The **getParam(...)** method returns the value of a parameter. A video stabiliser defines the method in such a way that it can be called from any thread. Method declaration:

```cpp
[[nodiscard]] virtual float getParam(VStabiliserParam id) = 0;
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| id        | ID of the parameter according to [VStabiliserParam](#vstabiliserparam-enum) enum. |

**Returns:** value of the parameter or **-1** if the video stabiliser does not support the parameter. An offset can have the value **-1** too: the [getParams(...)](#getparams-method) method returns the offsets without this ambiguity.



## getParams method

The **getParams(...)** method returns the values of all parameters. A video stabiliser defines the method in such a way that it can be called from any thread. Method declaration:

```cpp
virtual void getParams(VStabiliserParams& params) = 0;
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| params    | Output object of the [VStabiliserParams](#vstabiliserparams-class-description) class. Its fields have the values which the [getParam(...)](#getparam-method) method returns. |



## executeCommand method

The **executeCommand(...)** method executes a command. A video stabiliser defines the method in such a way that it can be called from any thread. Method declaration:

```cpp
[[nodiscard]] virtual bool executeCommand(
        VStabiliserCommand id, float value = 0.0f) = 0;
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| id        | ID of the command according to [VStabiliserCommand](#vstabilisercommand-enum) enum. |
| value     | Argument of the command. The argument of every command is described in [VStabiliserCommand](#vstabilisercommand-enum) enum. The video stabiliser checks the argument before use: it can be NaN, infinity or outside the range of the argument. |

**Returns:** TRUE if the command is executed or FALSE if not.



## stabilise method

The **stabilise(...)** method stabilises a video frame. A program calls the method for every video frame of the video, one after the other. The video stabiliser defines if the method can be called from several threads. Method declaration:

```cpp
[[nodiscard]] virtual bool stabilise(Frame& src, Frame& dst) = 0;
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| src       | Source video frame ([Frame](https://rapidpixel.constantrobotics.com/docs/Service/Frame.html) class). A video stabiliser processes only raw video frames (not compressed pixel formats). It can support all raw pixel formats of the [Frame](https://rapidpixel.constantrobotics.com/docs/Service/Frame.html) class or a part of them. |
| dst       | Output video frame. It has the pixel format of the source video frame. If the stabilisation is disabled (the parameter **MODE** is 0) the video stabiliser copies the source video frame to it. |

**Returns:** TRUE if the video frame is processed or FALSE if not.



## getOffsets method

The **getOffsets(...)** method returns the offsets which the video stabiliser applied to the last video frame processed by the [stabilise(...)](#stabilise-method) method. A video stabiliser defines the method in such a way that it can be called from any thread. Method declaration:

```cpp
virtual void getOffsets(float& dX, float& dY, float& dA) = 0;
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| dX        | Output value: horizontal offset of the image, pixels.        |
| dY        | Output value: vertical offset of the image, pixels.          |
| dA        | Output value: rotation angle of the image, radians.          |



## encodeSetParamCommand method

The **encodeSetParamCommand(...)** method encodes a command which sets a parameter. A program which controls a video stabiliser on another computer sends the encoded data over its communication channel, and the program with the video stabiliser executes it with the [decodeAndExecuteCommand(...)](#decodeandexecutecommand-method) method. The ID and the value are not checked. The method is static: it is called without an object of the class, from any thread. Method declaration:

```cpp
static void encodeSetParamCommand(
        uint8_t* data, int32_t& size, VStabiliserParam id, float value);
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| data      | Pointer to the buffer for the encoded command. The buffer must have at least 11 bytes: the method cannot check its size. If nullptr nothing is encoded. The pointer is used only during the call. |
| size      | Output value: size of the encoded command. It is 11 bytes, or 0 if **data** is nullptr. |
| id        | ID of the parameter according to [VStabiliserParam](#vstabiliserparam-enum) enum. |
| value     | Value of the parameter.                                      |

**Table 2** - Data of an encoded command. The numbers of 4 bytes are stored with the least significant byte first. The argument and the value are IEEE 754 single precision values.

| Position | Size, bytes | Value                                                        |
| -------- | ----------- | ------------------------------------------------------------ |
| 0        | 1           | Type of the command: **0x00** - a command ([encodeCommand(...)](#encodecommand-method) method), **0x01** - a command which sets a parameter. |
| 1        | 1           | Major version of the library.                                |
| 2        | 1           | Minor version of the library.                                |
| 3        | 4           | ID: the value of [VStabiliserCommand](#vstabilisercommand-enum) enum or of [VStabiliserParam](#vstabiliserparam-enum) enum. |
| 7        | 4           | Argument of the command or value of the parameter.           |

Example:

```cpp
constexpr size_t COMMAND_SIZE{11U};
constexpr float OFFSET_LIMIT{100.0f};
std::array<uint8_t, COMMAND_SIZE> data{};
int32_t size{0};
rapidpixel::VStabiliser::encodeSetParamCommand(
        data.data(), size, rapidpixel::VStabiliserParam::X_OFFSET_LIMIT,
        OFFSET_LIMIT);
std::cout << "Size of the command: " << size << " bytes" << std::endl;
```

Console output:

```bash
Size of the command: 11 bytes
```



## encodeCommand method

The **encodeCommand(...)** method encodes a command. The data has the format of **Table 2**. A program which controls a video stabiliser on another computer sends the encoded data over its communication channel, and the program with the video stabiliser executes it with the [decodeAndExecuteCommand(...)](#decodeandexecutecommand-method) method. The ID and the argument are not checked. The method is static: it is called without an object of the class, from any thread. Method declaration:

```cpp
static void encodeCommand(
        uint8_t* data, int32_t& size, VStabiliserCommand id,
        float value = 0.0f);
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| data      | Pointer to the buffer for the encoded command. The buffer must have at least 11 bytes: the method cannot check its size. If nullptr nothing is encoded. The pointer is used only during the call. |
| size      | Output value: size of the encoded command. It is 11 bytes, or 0 if **data** is nullptr. |
| id        | ID of the command according to [VStabiliserCommand](#vstabilisercommand-enum) enum. |
| value     | Argument of the command. The argument of every command is described in [VStabiliserCommand](#vstabilisercommand-enum) enum. The data of a command without an argument has the default value. |

Example:

```cpp
constexpr size_t COMMAND_SIZE{11U};
constexpr float HOLD_TIME{1200.0f};
std::array<uint8_t, COMMAND_SIZE> data{};
int32_t size{0};
rapidpixel::VStabiliser::encodeCommand(
        data.data(), size, rapidpixel::VStabiliserCommand::HOLD_MSEC,
        HOLD_TIME);
std::cout << "Size of the command: " << size << " bytes" << std::endl;
```

Console output:

```bash
Size of the command: 11 bytes
```



## decodeCommand method

The **decodeCommand(...)** method decodes a command which the [encodeCommand(...)](#encodecommand-method) or [encodeSetParamCommand(...)](#encodesetparamcommand-method) method encoded. The data is not trusted: the method checks the size, the type, the version and the ID before it sets the output values. It accepts only data whose version bytes are the major and the minor version of the library which decodes it. The value is not checked: the video stabiliser checks it before use. The method is static: it is called without an object of the class, from any thread. Method declaration:

```cpp
[[nodiscard]] static int32_t decodeCommand(
        uint8_t* data, int32_t size, VStabiliserParam& paramId,
        VStabiliserCommand& commandId, float& value);
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| data      | Pointer to the encoded command. Must not be nullptr. The method does not change the data. The pointer is used only during the call. |
| size      | Size of the encoded command, bytes. Must be 11.              |
| paramId   | Output value: ID of the parameter according to [VStabiliserParam](#vstabiliserparam-enum) enum. It is set only if the method returns **1**. |
| commandId | Output value: ID of the command according to [VStabiliserCommand](#vstabilisercommand-enum) enum. It is set only if the method returns **0**. |
| value     | Output value: argument of the command or value of the parameter. It is not changed if the method returns **-1**. |

**Returns:** **0** if a command is decoded, **1** if a command which sets a parameter is decoded or **-1** if the data is not valid (the pointer is nullptr, the size is not 11 bytes, the type or the version is not the one of **Table 2**, or the ID is not an ID of [VStabiliserCommand](#vstabilisercommand-enum) or [VStabiliserParam](#vstabiliserparam-enum) enum).

Example:

```cpp
// Encode a command.
constexpr size_t COMMAND_SIZE{11U};
constexpr float HOLD_TIME{1200.0f};
std::array<uint8_t, COMMAND_SIZE> data{};
int32_t size{0};
rapidpixel::VStabiliser::encodeCommand(
        data.data(), size, rapidpixel::VStabiliserCommand::HOLD_MSEC,
        HOLD_TIME);

// Decode the command.
rapidpixel::VStabiliserParam paramId{rapidpixel::VStabiliserParam::TYPE};
rapidpixel::VStabiliserCommand commandId{
    rapidpixel::VStabiliserCommand::RESET};
float value{0.0f};
const int32_t result{rapidpixel::VStabiliser::decodeCommand(
        data.data(), size, paramId, commandId, value)};
if ((result == 0) && (commandId == rapidpixel::VStabiliserCommand::HOLD_MSEC))
{
    std::cout << "Hold time: " << value << " ms" << std::endl;
}
```

Console output:

```bash
Hold time: 1200 ms
```



## decodeAndExecuteCommand method

The **decodeAndExecuteCommand(...)** method decodes a command which the [encodeCommand(...)](#encodecommand-method) or [encodeSetParamCommand(...)](#encodesetparamcommand-method) method encoded and executes it: a command is executed as the [executeCommand(...)](#executecommand-method) method does, and a parameter is set as the [setParam(...)](#setparam-method) method does. A video stabiliser defines the method in such a way that it can be called from any thread. Method declaration:

```cpp
[[nodiscard]] virtual bool decodeAndExecuteCommand(
        uint8_t* data, int32_t size) = 0;
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| data      | Pointer to the encoded command. The pointer is used only during the call. |
| size      | Size of the encoded command, bytes.                          |

**Returns:** TRUE if the command is decoded and executed or FALSE if not (the data is not a valid command, see the [decodeCommand(...)](#decodecommand-method) method, or the video stabiliser does not accept the command).

The method of the video stabiliser in the folder **example**:

```cpp
bool rapidpixel::CustomVStabiliser::decodeAndExecuteCommand(
        uint8_t* data, int32_t size)
{
    // The decoder checks the pointer, the size, the version and the ID.
    VStabiliserCommand commandId{VStabiliserCommand::RESET};
    VStabiliserParam paramId{VStabiliserParam::LOG_MODE};
    float value{0.0f};
    const int32_t dataType{
        VStabiliser::decodeCommand(data, size, paramId, commandId, value)};

    bool result{false};
    if (dataType == 0)
    {
        result = executeCommand(commandId, value);
    }
    else if (dataType == 1)
    {
        result = setParam(paramId, value);
    }
    else
    {
        // The data is not a command: nothing is executed.
    }

    return result;
}
```



# Data structures



## VStabiliserCommand enum

The enum lists the commands of a video stabiliser. It is declared in the **VStabiliser.h** file. A video stabiliser can support a part of the commands: the [executeCommand(...)](#executecommand-method) method returns FALSE for the others. Enum declaration:

```cpp
enum class VStabiliserCommand : int32_t
{
    /// Reset the stabilisation algorithm.
    RESET = 1,
    /// Enable the stabilisation.
    ON,
    /// Disable the stabilisation.
    OFF,
    /// Hold the stabilisation for some time, for example while a pan-tilt
    /// moves.
    HOLD_MSEC
};
```

**Table 3** - Commands of a video stabiliser.

| Command   | Description                                                  |
| --------- | ------------------------------------------------------------ |
| RESET     | Reset the stabilisation algorithm. No argument.              |
| ON        | Enable the stabilisation. The param MODE is 1 after the command. No argument. |
| OFF       | Disable the stabilisation. The param MODE is 0 after the command. No argument. |
| HOLD_MSEC | Hold the stabilisation for some time. The video stabiliser does not stabilise the video frames during this time, for example while a pan-tilt moves the camera. Argument: time, milliseconds. |



## VStabiliserParam enum

The enum lists the parameters of a video stabiliser. It is declared in the **VStabiliser.h** file. A video stabiliser can support a part of the parameters. The methods [setParam(...)](#setparam-method) and [getParam(...)](#getparam-method) set and return one parameter, and the fields of the [VStabiliserParams](#vstabiliserparams-class-description) class hold the values of all parameters. Enum declaration:

```cpp
enum class VStabiliserParam : int32_t
{
    /// Scale factor of the video frame for processing.
    SCALE_FACTOR = 1,
    /// Maximum horizontal shift of the image per video frame, pixels.
    X_OFFSET_LIMIT,
    /// Maximum vertical shift of the image per video frame, pixels.
    Y_OFFSET_LIMIT,
    /// Maximum rotation angle of the image per video frame, radians.
    A_OFFSET_LIMIT,
    /// Horizontal smoothing coefficient of constant camera motion.
    X_FILTER_COEFF,
    /// Vertical smoothing coefficient of constant camera motion.
    Y_FILTER_COEFF,
    /// Rotational smoothing coefficient of constant camera motion.
    A_FILTER_COEFF,
    /// Stabilisation mode:
    MODE,
    /// Mode of the borders of the image.
    TRANSPARENT_BORDER,
    /// Constant horizontal offset of the image, pixels.
    CONST_X_OFFSET,
    /// Constant vertical offset of the image, pixels.
    CONST_Y_OFFSET,
    /// Constant rotation angle of the image, radians.
    CONST_A_OFFSET,
    /// Instant (for one video frame) horizontal offset of the image, pixels.
    INSTANT_X_OFFSET,
    /// Instant (for one video frame) vertical offset of the image, pixels.
    INSTANT_Y_OFFSET,
    /// Instant (for one video frame) rotation angle of the image, radians.
    INSTANT_A_OFFSET,
    /// Type of the algorithm.
    TYPE,
    /// Cut frequency, Hz.
    CUT_FREQUENCY_HZ,
    /// Frame rate of the input video, frames per second.
    FPS,
    /// Processing time of the last video frame, microseconds.
    PROCESSING_TIME_MKS,
    /// Logging mode.
    LOG_MODE,
    /// Backend for the computations.
    BACKEND,
    /// Custom param.
    CUSTOM_1,
    /// Custom param.
    CUSTOM_2,
    /// Custom param.
    CUSTOM_3
};
```

**Table 4** - Parameters of a video stabiliser.

| Parameter           | Access       | Description                                                  |
| ------------------- | ------------ | ------------------------------------------------------------ |
| SCALE_FACTOR        | read / write | Scale factor of the video frame for processing. Depends on implementation. By default:<br />1 - the original size of the video frame is processed,<br />2 - the width and the height are divided by 2,<br />3 - the width and the height are divided by 3. |
| X_OFFSET_LIMIT      | read / write | Maximum horizontal shift of the image per video frame, pixels. If the shift is larger the video stabiliser should compensate only X_OFFSET_LIMIT. |
| Y_OFFSET_LIMIT      | read / write | Maximum vertical shift of the image per video frame, pixels. If the shift is larger the video stabiliser should compensate only Y_OFFSET_LIMIT. |
| A_OFFSET_LIMIT      | read / write | Maximum rotation angle of the image per video frame, radians. If the absolute angle is larger the video stabiliser should compensate only A_OFFSET_LIMIT. |
| X_FILTER_COEFF      | read / write | Horizontal smoothing coefficient of constant camera motion. The range depends on implementation. By default it is from 0 to 1:<br />0 - the constant camera motion is not compensated and the video is not stabilised,<br />1 - the constant camera motion is not smoothed: the current shift of the image is compensated completely. |
| Y_FILTER_COEFF      | read / write | Vertical smoothing coefficient of constant camera motion. The range depends on implementation. By default it is from 0 to 1:<br />0 - the constant camera motion is not compensated and the video is not stabilised,<br />1 - the constant camera motion is not smoothed: the current shift of the image is compensated completely. |
| A_FILTER_COEFF      | read / write | Rotational smoothing coefficient of constant camera motion. The range depends on implementation. By default it is from 0 to 1:<br />0 - the constant camera motion is not compensated and the video is not stabilised,<br />1 - the constant camera motion is not smoothed: the current shift of the image is compensated completely. |
| MODE                | read / write | Stabilisation mode:<br />0 - off (the video stabiliser only copies the video frame),<br />1 - on. |
| TRANSPARENT_BORDER  | read / write | Mode of the borders of the image. An implementation can have other modes. By default:<br />0 - not transparent (black borders),<br />1 - transparent (parts of previous video frames). |
| CONST_X_OFFSET      | read / write | Constant horizontal offset of the image, pixels. The video stabiliser should add it to every processed video frame. |
| CONST_Y_OFFSET      | read / write | Constant vertical offset of the image, pixels. The video stabiliser should add it to every processed video frame. |
| CONST_A_OFFSET      | read / write | Constant rotation angle of the image, radians. The video stabiliser should add it to every processed video frame. |
| INSTANT_X_OFFSET    | read / write | Instant (for one video frame) horizontal offset of the image, pixels. The video stabiliser should add it to the next processed video frame. |
| INSTANT_Y_OFFSET    | read / write | Instant (for one video frame) vertical offset of the image, pixels. The video stabiliser should add it to the next processed video frame. |
| INSTANT_A_OFFSET    | read / write | Instant (for one video frame) rotation angle of the image, radians. The video stabiliser should add it to the next processed video frame. |
| TYPE                | read / write | Type of the algorithm. An implementation can have other values. By default:<br />0 - 2D type 1: horizontal and vertical stabilisation,<br />1 - 2D type 2: horizontal and vertical stabilisation,<br />2 - 3D: horizontal, vertical and rotational stabilisation. |
| CUT_FREQUENCY_HZ    | read / write | Cut frequency, Hz. The video stabiliser blocks the vibrations with a frequency > CUT_FREQUENCY_HZ. |
| FPS                 | read / write | Frame rate of the input video, frames per second.            |
| PROCESSING_TIME_MKS | read only    | Processing time of the last video frame, microseconds. Read only: set by video stabiliser. |
| LOG_MODE            | read / write | Logging mode. Values:<br />0 - Disable,<br />1 - Only file,<br />2 - Only terminal (console),<br />3 - File and terminal (console). |
| BACKEND             | read / write | Backend for the computations. Depends on implementation.     |
| CUSTOM_1            | read / write | Custom param. Depends on implementation.                     |
| CUSTOM_2            | read / write | Custom param. Depends on implementation.                     |
| CUSTOM_3            | read / write | Custom param. Depends on implementation.                     |



## VStabiliserParamsMask struct

The structure selects the fields of the [VStabiliserParams](#vstabiliserparams-class-description) class which the **encode(...)** method writes: a field is encoded if the flag with its name is true. The flags of the instant offsets are false by default: an instant offset belongs to one video frame. The structure is declared in the **VStabiliser.h** file. Structure declaration:

```cpp
struct VStabiliserParamsMask
{
    /// Serialize scaleFactor field.
    bool scaleFactor{true};
    /// Serialize xOffsetLimit field.
    bool xOffsetLimit{true};
    /// Serialize yOffsetLimit field.
    bool yOffsetLimit{true};
    /// Serialize aOffsetLimit field.
    bool aOffsetLimit{true};
    /// Serialize xFilterCoeff field.
    bool xFilterCoeff{true};
    /// Serialize yFilterCoeff field.
    bool yFilterCoeff{true};
    /// Serialize aFilterCoeff field.
    bool aFilterCoeff{true};
    /// Serialize enable field.
    bool enable{true};
    /// Serialize transparentBorder field.
    bool transparentBorder{true};
    /// Serialize constXOffset field.
    bool constXOffset{true};
    /// Serialize constYOffset field.
    bool constYOffset{true};
    /// Serialize constAOffset field.
    bool constAOffset{true};
    /// Serialize instantXOffset field.
    bool instantXOffset{false};
    /// Serialize instantYOffset field.
    bool instantYOffset{false};
    /// Serialize instantAOffset field.
    bool instantAOffset{false};
    /// Serialize type field.
    bool type{true};
    /// Serialize cutFrequencyHz field.
    bool cutFrequencyHz{true};
    /// Serialize fps field.
    bool fps{true};
    /// Serialize processingTimeMks field.
    bool processingTimeMks{true};
    /// Serialize logMod field.
    bool logMod{true};
    /// Serialize backend field.
    bool backend{true};
    /// Serialize custom1 field.
    bool custom1{true};
    /// Serialize custom2 field.
    bool custom2{true};
    /// Serialize custom3 field.
    bool custom3{true};
};
```



# VStabiliserParams class description



## VStabiliserParams class declaration

The **VStabiliserParams** class holds the values of all parameters of a video stabiliser. A program initializes a video stabiliser with an object of the class (see the [initVStabiliser(...)](#initvstabiliser-method) method) and gets the values of all parameters in it (see the [getParams(...)](#getparams-method) method). The class encodes and decodes the parameters (methods **encode(...)** and **decode(...)**), and the macro **JSON_READABLE** of the **ConfigReader** library makes an object readable from a JSON file and writable to it. The class is declared in the **VStabiliser.h** file. It does not check the values of its fields: the video stabiliser checks them before use. The class is not thread-safe: an object must not be accessed from several threads at the same time without external synchronization. Class declaration:

```cpp
class VStabiliserParams
{
public:

    /// Default maximum horizontal and vertical shift of the image, pixels.
    static constexpr int32_t DEFAULT_OFFSET_LIMIT{150};
    /// Default maximum rotation angle of the image, radians.
    static constexpr float DEFAULT_ANGLE_LIMIT{10.0f};
    /// Default smoothing coefficient of constant camera motion.
    static constexpr float DEFAULT_FILTER_COEFF{0.9f};
    /// Default cut frequency, Hz.
    static constexpr float DEFAULT_CUT_FREQUENCY_HZ{2.0f};
    /// Default frame rate of the input video, frames per second.
    static constexpr float DEFAULT_FPS{30.0f};

    /// Scale factor of the video frame for processing.
    int32_t scaleFactor{1};
    /// Maximum horizontal shift of the image per video frame, pixels.
    int32_t xOffsetLimit{DEFAULT_OFFSET_LIMIT};
    /// Maximum vertical shift of the image per video frame, pixels.
    int32_t yOffsetLimit{DEFAULT_OFFSET_LIMIT};
    /// Maximum rotation angle of the image per video frame, radians.
    float aOffsetLimit{DEFAULT_ANGLE_LIMIT};
    /// Horizontal smoothing coefficient of constant camera motion.
    float xFilterCoeff{DEFAULT_FILTER_COEFF};
    /// Vertical smoothing coefficient of constant camera motion.
    float yFilterCoeff{DEFAULT_FILTER_COEFF};
    /// Rotational smoothing coefficient of constant camera motion.
    float aFilterCoeff{DEFAULT_FILTER_COEFF};
    /// Stabilisation mode: false - off (the video stabiliser only copies the
    /// video frame), true - on.
    bool enable{true};
    /// Transparent borders of the image: false - not transparent (black
    /// borders), true - transparent (parts of previous video frames).
    bool transparentBorder{true};
    /// Constant horizontal offset of the image, pixels.
    int32_t constXOffset{0};
    /// Constant vertical offset of the image, pixels.
    int32_t constYOffset{0};
    /// Constant rotation angle of the image, radians.
    float constAOffset{0.0f};
    /// Instant (for one video frame) horizontal offset of the image, pixels.
    int32_t instantXOffset{0};
    /// Instant (for one video frame) vertical offset of the image, pixels.
    int32_t instantYOffset{0};
    /// Instant (for one video frame) rotation angle of the image, radians.
    float instantAOffset{0.0f};
    /// Type of the algorithm.
    int32_t type{2};
    /// Cut frequency, Hz.
    float cutFrequencyHz{DEFAULT_CUT_FREQUENCY_HZ};
    /// Frame rate of the input video, frames per second.
    float fps{DEFAULT_FPS};
    /// Processing time of the last video frame, microseconds.
    int32_t processingTimeMks{0};
    /// Logging mode.
    int32_t logMod{0};
    /// Backend for the computations.
    int32_t backend{0};
    /// Custom param.
    float custom1{0.0f};
    /// Custom param.
    float custom2{0.0f};
    /// Custom param.
    float custom3{0.0f};

    /// Macro from ConfigReader to make params readable/writable from JSON.
    JSON_READABLE(VStabiliserParams, scaleFactor, xOffsetLimit, yOffsetLimit,
                  aOffsetLimit, xFilterCoeff, yFilterCoeff, aFilterCoeff,
                  enable, transparentBorder, constXOffset, constYOffset,
                  constAOffset, type, cutFrequencyHz, fps, logMod, backend,
                  custom1, custom2, custom3)

    /// Encode (serialize) params.
    [[nodiscard]] bool encode(uint8_t* data, int32_t bufferSize, int32_t& size,
                              VStabiliserParamsMask* mask = nullptr) const;

    /// Decode (deserialize) params encoded by encode(...) method.
    [[nodiscard]] bool decode(uint8_t* data, int32_t dataSize);
};
```

**Table 5** - Fields of the **VStabiliserParams** class.

| Field             | Type    | Description                                                  |
| ----------------- | ------- | ------------------------------------------------------------ |
| scaleFactor       | int32_t | Scale factor of the video frame for processing. Depends on implementation. By default:<br />1 - the original size of the video frame is processed,<br />2 - the width and the height are divided by 2,<br />3 - the width and the height are divided by 3. Default value: 1. |
| xOffsetLimit      | int32_t | Maximum horizontal shift of the image per video frame, pixels. If the shift is larger the video stabiliser should compensate only xOffsetLimit. Default value: 150. |
| yOffsetLimit      | int32_t | Maximum vertical shift of the image per video frame, pixels. If the shift is larger the video stabiliser should compensate only yOffsetLimit. Default value: 150. |
| aOffsetLimit      | float   | Maximum rotation angle of the image per video frame, radians. If the absolute angle is larger the video stabiliser should compensate only aOffsetLimit. Default value: 10.0. |
| xFilterCoeff      | float   | Horizontal smoothing coefficient of constant camera motion. The range depends on implementation. By default it is from 0 to 1:<br />0 - the constant camera motion is not compensated and the video is not stabilised,<br />1 - the constant camera motion is not smoothed: the current shift of the image is compensated completely. Default value: 0.9. |
| yFilterCoeff      | float   | Vertical smoothing coefficient of constant camera motion. The range depends on implementation. By default it is from 0 to 1:<br />0 - the constant camera motion is not compensated and the video is not stabilised,<br />1 - the constant camera motion is not smoothed: the current shift of the image is compensated completely. Default value: 0.9. |
| aFilterCoeff      | float   | Rotational smoothing coefficient of constant camera motion. The range depends on implementation. By default it is from 0 to 1:<br />0 - the constant camera motion is not compensated and the video is not stabilised,<br />1 - the constant camera motion is not smoothed: the current shift of the image is compensated completely. Default value: 0.9. |
| enable            | bool    | Stabilisation mode: false - off (the video stabiliser only copies the video frame), true - on. Default value: true. |
| transparentBorder | bool    | Transparent borders of the image: false - not transparent (black borders), true - transparent (parts of previous video frames). Default value: true. |
| constXOffset      | int32_t | Constant horizontal offset of the image, pixels. The video stabiliser should add it to every processed video frame. Default value: 0. |
| constYOffset      | int32_t | Constant vertical offset of the image, pixels. The video stabiliser should add it to every processed video frame. Default value: 0. |
| constAOffset      | float   | Constant rotation angle of the image, radians. The video stabiliser should add it to every processed video frame. Default value: 0.0. |
| instantXOffset    | int32_t | Instant (for one video frame) horizontal offset of the image, pixels. The video stabiliser should add it to the next processed video frame. Default value: 0. |
| instantYOffset    | int32_t | Instant (for one video frame) vertical offset of the image, pixels. The video stabiliser should add it to the next processed video frame. Default value: 0. |
| instantAOffset    | float   | Instant (for one video frame) rotation angle of the image, radians. The video stabiliser should add it to the next processed video frame. Default value: 0.0. |
| type              | int32_t | Type of the algorithm. An implementation can have other values. By default:<br />0 - 2D type 1: horizontal and vertical stabilisation,<br />1 - 2D type 2: horizontal and vertical stabilisation,<br />2 - 3D: horizontal, vertical and rotational stabilisation. Default value: 2. |
| cutFrequencyHz    | float   | Cut frequency, Hz. The video stabiliser blocks the vibrations with a frequency > cutFrequencyHz. Default value: 2.0. |
| fps               | float   | Frame rate of the input video, frames per second. Default value: 30.0. |
| processingTimeMks | int32_t | Processing time of the last video frame, microseconds. Read only: set by video stabiliser. Default value: 0. |
| logMod            | int32_t | Logging mode. Values:<br />0 - Disable,<br />1 - Only file,<br />2 - Only terminal (console),<br />3 - File and terminal (console). Default value: 0. |
| backend           | int32_t | Backend for the computations. Depends on implementation. Default value: 0. |
| custom1           | float   | Custom param. Depends on implementation. Default value: 0.0. |
| custom2           | float   | Custom param. Depends on implementation. Default value: 0.0. |
| custom3           | float   | Custom param. Depends on implementation. Default value: 0.0. |



## Serialize params

The **encode(...)** method serializes the params into a buffer, for example to send them over a communication channel. The mask excludes fields from the data. The method does not change the object. Method declaration:

```cpp
[[nodiscard]] bool encode(uint8_t* data, int32_t bufferSize, int32_t& size,
                          VStabiliserParamsMask* mask = nullptr) const;
```

| Parameter  | Description                                                  |
| ---------- | ------------------------------------------------------------ |
| data       | Pointer to the buffer for the encoded data. Must not be nullptr. The buffer belongs to the caller. The pointer is used only during the call. |
| bufferSize | Size of the buffer, bytes. Must be at least 96 bytes (the size of the data with all fields), also when the mask excludes fields. |
| size       | Output value: size of the encoded data, bytes. It is 0 if the params are not encoded. |
| mask       | Pointer to the [VStabiliserParamsMask](#vstabiliserparamsmask-struct) structure. If the pointer is nullptr all fields are encoded, also the instant offsets. The pointer is used only during the call. |

**Returns:** TRUE if the params are encoded or FALSE if not (the pointer to the buffer is nullptr or the buffer is smaller than 96 bytes). If FALSE is returned the buffer is not changed.

**Table 6** - Format of the encoded data. The size of the data is from 6 bytes (no fields) to 96 bytes (all fields).

| Bytes  | Content                                                      |
| ------ | ------------------------------------------------------------ |
| 1      | Data type: **0x02**.                                         |
| 1      | Major version of the library.                                |
| 1      | Minor version of the library.                                |
| 3      | Mask of the fields in the order of the [VStabiliserParamsMask](#vstabiliserparamsmask-struct) structure: bit **0x80** of the first byte - **scaleFactor**, bit **0x40** of the first byte - **xOffsetLimit** and so on to bit **0x01** of the last byte - **custom3**. |
| 0 - 90 | Fields whose bit of the mask is 1, in the order of the [VStabiliserParamsMask](#vstabiliserparamsmask-struct) structure, without gaps. An **int32_t** field: 4 bytes, two's complement value, the least significant byte first. A **float** field: 4 bytes, IEEE 754 single precision value, the least significant byte first. A **bool** field: 1 byte, 0 (false) or 1 (true). |

All fields are encoded. Example:

```cpp
// Prepare params.
constexpr int32_t OFFSET_LIMIT{100};
rapidpixel::VStabiliserParams params{};
params.xOffsetLimit = OFFSET_LIMIT;

// Encode (serialize) all params.
constexpr size_t BUFFER_SIZE{256U};
std::array<uint8_t, BUFFER_SIZE> buffer{};
int32_t size{0};
if (!params.encode(buffer.data(), static_cast<int32_t>(buffer.size()), size))
{
    std::cerr << "Can't encode params" << std::endl;
    return false;
}
std::cout << "Encoded data size: " << size << " bytes" << std::endl;
```

Console output:

```bash
Encoded data size: 96 bytes
```

The mask excludes the field **scaleFactor**. The flags of the instant offsets have their default value: these fields are excluded too. Example:

```cpp
// Prepare params.
constexpr int32_t OFFSET_LIMIT{100};
rapidpixel::VStabiliserParams params{};
params.xOffsetLimit = OFFSET_LIMIT;

// Prepare the mask: the scale factor is not encoded.
rapidpixel::VStabiliserParamsMask mask{};
mask.scaleFactor = false;

// Encode (serialize) params.
constexpr size_t BUFFER_SIZE{256U};
std::array<uint8_t, BUFFER_SIZE> buffer{};
int32_t size{0};
if (!params.encode(buffer.data(), static_cast<int32_t>(buffer.size()), size,
                   &mask))
{
    std::cerr << "Can't encode params" << std::endl;
    return false;
}
std::cout << "Encoded data size: " << size << " bytes" << std::endl;
```

Console output:

```bash
Encoded data size: 80 bytes
```



## Deserialize params

The **decode(...)** method deserializes params which the **encode(...)** method encoded, for example after they are received from a communication channel. The data is not trusted: the method checks the data type, the version and the size of the data before it reads a field, and it never reads outside of the given size. The method accepts only data whose version bytes are the major and the minor version of the library which decodes it. A field which is not in the data is set to 0 (false for a **bool** field). Any byte of a **bool** field which is not 0 is read as true. The bytes after the last field are ignored. The values are not checked against any range: the video stabiliser checks them before use. Method declaration:

```cpp
[[nodiscard]] bool decode(uint8_t* data, int32_t dataSize);
```

| Parameter | Description                                                  |
| --------- | ------------------------------------------------------------ |
| data      | Pointer to the encoded data. Must not be nullptr. The method does not change the data. The pointer is used only during the call. |
| dataSize  | Size of the encoded data, bytes: the number of bytes which can be read from the pointer. |

**Returns:** TRUE if the params are decoded or FALSE if not (the pointer is nullptr, the size is smaller than 6 bytes, the data type or the version is not the one of **Table 6**, or the data ends before the last field of the mask). If FALSE is returned the object is not changed.

Example:

```cpp
// Prepare params.
constexpr int32_t OFFSET_LIMIT{100};
rapidpixel::VStabiliserParams params{};
params.xOffsetLimit = OFFSET_LIMIT;

// Encode (serialize) all params.
constexpr size_t BUFFER_SIZE{256U};
std::array<uint8_t, BUFFER_SIZE> buffer{};
int32_t size{0};
if (!params.encode(buffer.data(), static_cast<int32_t>(buffer.size()), size))
{
    std::cerr << "Can't encode params" << std::endl;
    return false;
}

// Decode (deserialize) params.
rapidpixel::VStabiliserParams decodedParams{};
if (!decodedParams.decode(buffer.data(), size))
{
    std::cerr << "Can't decode params" << std::endl;
    return false;
}
std::cout << "Horizontal limit: " << decodedParams.xOffsetLimit << std::endl;
```

Console output:

```bash
Horizontal limit: 100
```



## Read params from JSON file and write to JSON file

The **ConfigReader** library reads the params from a JSON file and writes them to a JSON file. Example:

```cpp
// Write params to the file.
constexpr int32_t OFFSET_LIMIT{100};
constexpr float FPS{25.0f};
rapidpixel::VStabiliserParams in{};
in.xOffsetLimit = OFFSET_LIMIT;
in.fps = FPS;
rapidpixel::ConfigReader inConfig{};
if (!inConfig.set(in, "VStabiliserParams"))
{
    std::cerr << "Can't copy params to the config reader" << std::endl;
    return false;
}
if (!inConfig.writeToFile("VStabiliserParams.json"))
{
    std::cerr << "Can't write params to the file" << std::endl;
    return false;
}

// Read params from the file.
rapidpixel::ConfigReader outConfig{};
rapidpixel::VStabiliserParams out{};
if (!outConfig.readFromFile("VStabiliserParams.json"))
{
    std::cerr << "Can't read the file" << std::endl;
    return false;
}
if (!outConfig.get(out, "VStabiliserParams"))
{
    std::cerr << "Can't read params from the document" << std::endl;
    return false;
}
std::cout << "Horizontal limit: " << out.xOffsetLimit << ", frame rate: "
          << out.fps << std::endl;
```

Console output:

```bash
Horizontal limit: 100, frame rate: 25
```

The file **VStabiliserParams.json** of the example:

```json
{
    "VStabiliserParams": {
        "scaleFactor": 1,
        "xOffsetLimit": 100,
        "yOffsetLimit": 150,
        "aOffsetLimit": 10.0,
        "xFilterCoeff": 0.89999997615814209,
        "yFilterCoeff": 0.89999997615814209,
        "aFilterCoeff": 0.89999997615814209,
        "enable": true,
        "transparentBorder": true,
        "constXOffset": 0,
        "constYOffset": 0,
        "constAOffset": 0.0,
        "type": 2,
        "cutFrequencyHz": 2.0,
        "fps": 25.0,
        "logMod": 0,
        "backend": 0,
        "custom1": 0.0,
        "custom2": 0.0,
        "custom3": 0.0
    }
}
```

All fields of the **JSON_READABLE** macro are required. The **get(...)** method of **ConfigReader** returns FALSE and does not change the params object if the section is not in the document, if a field is not in the section or if a value can't be converted to the type of the field. A field of the section which the class does not have is ignored. The values are not checked against any range: the video stabiliser checks them before use. The fields which belong to one video frame are not in the file: **instantXOffset**, **instantYOffset**, **instantAOffset** and **processingTimeMks**.



# Build and connect to your project



## Build stand alone

The repository has no sub-repositories. The libraries which **VStabiliser** depends on (**Frame** and **ConfigReader**) are placed in the same folder as **VStabiliser**: copy their folders, for example from the folder **modules** of the RapidPixel SDK. The structure of the folder:

```bash
<work folder>
    VStabiliser
    Frame
    ConfigReader
```

The commands to build the library, the test application and the example:

```bash
cd VStabiliser
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

The applications **VStabiliserParamsTest** and **VStabiliserExample** are in the folder **bin** of the build folder (in the folder **bin/Release** with the Visual Studio generator). When **VStabiliser** is the top-level CMake project, its main **CMakeLists.txt** file adds the folders **../Frame** and **../ConfigReader** before the library. If a folder does not exist, CMake stops with an error.



## CMake options

**Table 7** - CMake options of the repository. **${PARENT}** is the prefix which the top-level project sets (empty if **VStabiliser** is the top-level project).

| Option                              | Default                                           | Description                                                  |
| ----------------------------------- | ------------------------------------------------- | ------------------------------------------------------------ |
| ${PARENT}_VSTABILISER               | ON                                                | Build the library.                                           |
| ${PARENT}_VSTABILISER_TEST          | ON (stand alone), OFF (included in other project) | Build the test application.                                  |
| ${PARENT}_VSTABILISER_EXAMPLE       | ON (stand alone), OFF (included in other project) | Build the example.                                           |
| ${PARENT}_VSTABILISER_FUZZ          | OFF                                               | Build the fuzz targets of the **VStabiliserParams::decode(...)** and **VStabiliser::decodeCommand(...)** methods. With another compiler than Clang on Linux CMake stops with an error. The option is set on the command line. |
| ${PARENT}_SUBMODULE_CACHE_OVERWRITE | ON                                                | Forced rewriting of the options above, except the option of the fuzz targets, in the CMake cache. The top-level project sets it to OFF when it includes **VStabiliser**. |
| CMAKE_BUILD_TYPE                    | Release (if not specified)                        | Build type.                                                  |



## Connect to your project

The library is connected to a CMake project as source code. For example, your repository has the structure:

```bash
CMakeLists.txt
src
    CMakeLists.txt
    yourLib.h
    yourLib.cpp
```

Create the folder **3rdparty** in your repository and copy the folders of the libraries **Frame**, **ConfigReader** and **VStabiliser** there (for example from the folder **modules** of the RapidPixel SDK). The structure of your repository with the libraries:

```bash
CMakeLists.txt
src
    CMakeLists.txt
    yourLib.h
    yourLib.cpp
3rdparty
    Frame
    ConfigReader
    VStabiliser
```

When **VStabiliser** is included in another project it does not add the libraries it depends on: your project adds **Frame** and **ConfigReader** by itself. If a library is not added, the build stops with the message of the compiler that the file **Frame.h** or **ConfigReader.h** is not found. Create the file **CMakeLists.txt** in the folder **3rdparty**:

```cmake
cmake_minimum_required(VERSION 3.13)

################################################################################
## 3RD-PARTY
## dependencies for the project
################################################################################
project(3rdparty LANGUAGES CXX)

################################################################################
## SETTINGS
## basic 3rd-party settings before use
################################################################################
# To inherit the top-level architecture when the project is used as a submodule.
SET(PARENT ${PARENT}_YOUR_PROJECT_3RDPARTY)
# Disable self-overwriting of parameters inside included subdirectories.
SET(${PARENT}_SUBMODULE_CACHE_OVERWRITE OFF CACHE BOOL "" FORCE)

################################################################################
## CONFIGURATION
## 3rd-party submodules configuration
################################################################################
SET(${PARENT}_SUBMODULE_FRAME                           ON  CACHE BOOL "" FORCE)
if (${PARENT}_SUBMODULE_FRAME)
    SET(${PARENT}_FRAME                                 ON  CACHE BOOL "" FORCE)
    SET(${PARENT}_FRAME_TEST                            OFF CACHE BOOL "" FORCE)
    SET(${PARENT}_FRAME_EXAMPLE                         OFF CACHE BOOL "" FORCE)
endif()

SET(${PARENT}_SUBMODULE_CONFIG_READER                   ON  CACHE BOOL "" FORCE)
if (${PARENT}_SUBMODULE_CONFIG_READER)
    SET(${PARENT}_CONFIG_READER                         ON  CACHE BOOL "" FORCE)
    SET(${PARENT}_CONFIG_READER_EXAMPLES                OFF CACHE BOOL "" FORCE)
endif()

SET(${PARENT}_SUBMODULE_VSTABILISER                     ON  CACHE BOOL "" FORCE)
if (${PARENT}_SUBMODULE_VSTABILISER)
    SET(${PARENT}_VSTABILISER                           ON  CACHE BOOL "" FORCE)
    SET(${PARENT}_VSTABILISER_TEST                      OFF CACHE BOOL "" FORCE)
    SET(${PARENT}_VSTABILISER_EXAMPLE                   OFF CACHE BOOL "" FORCE)
endif()

################################################################################
## INCLUDING SUBDIRECTORIES
## Adding subdirectories according to the 3rd-party configuration
################################################################################
if (${PARENT}_SUBMODULE_FRAME)
    add_subdirectory(Frame)
endif()

if (${PARENT}_SUBMODULE_CONFIG_READER)
    add_subdirectory(ConfigReader)
endif()

if (${PARENT}_SUBMODULE_VSTABILISER)
    add_subdirectory(VStabiliser)
endif()
```

The file **3rdparty/CMakeLists.txt** adds the folders **Frame**, **ConfigReader** and **VStabiliser** to your project (in this order: **VStabiliser** is added after the libraries it depends on) and switches the test application and the example off. The structure of your repository:

```bash
CMakeLists.txt
src
    CMakeLists.txt
    yourLib.h
    yourLib.cpp
3rdparty
    CMakeLists.txt
    Frame
    ConfigReader
    VStabiliser
```

Add the folder **3rdparty** at the end of the main **CMakeLists.txt** file of your repository:

```cmake
add_subdirectory(3rdparty)
```

Link the library in the file **src/CMakeLists.txt** of your repository:

```cmake
target_link_libraries(${PROJECT_NAME} VStabiliser)
```



# Portability

The encoded commands and the encoded params have the same bytes on every computer: they do not depend on the byte order of the processor. The library has no code for particular instruction sets.



# How to make custom implementation

A video stabiliser is a class which inherits the **VStabiliser** class. It defines all virtual methods of the interface. The folder **example** has a video stabiliser without a stabilisation algorithm: it keeps the parameters, checks the values which come from outside, copies the video frames and shows where the code of the algorithm is placed. The rules for a video stabiliser:

1. The methods **setParam(...)**, **getParam(...)**, **getParams(...)**, **executeCommand(...)**, **getOffsets(...)** and **decodeAndExecuteCommand(...)** can be called from several threads at the same time, also while the **stabilise(...)** method works. The example protects its parameters with a mutex.
2. The values of **setParam(...)**, **initVStabiliser(...)**, **executeCommand(...)** and **decodeAndExecuteCommand(...)** come from outside: the video stabiliser checks them and returns FALSE for a value which is not valid. The value of a parameter can be NaN or infinity.
3. The **decodeAndExecuteCommand(...)** method uses the static method [decodeCommand(...)](#decodecommand-method) and calls **executeCommand(...)** or **setParam(...)**.
4. The **getParams(...)** method returns the values which **getParam(...)** returns.
5. A command or a parameter which the video stabiliser does not support changes nothing.
6. The **stabilise(...)** method copies the source video frame to the output video frame if the parameter **MODE** is 0. An instant offset is used for one video frame only.

Declaration of the class of the example (file **example/CustomVStabiliser.h**):

```cpp
class CustomVStabiliser : public VStabiliser
{
public:

    /// Constructor.
    CustomVStabiliser() = default;

    /// Destructor.
    ~CustomVStabiliser() override = default;

    /// The copy constructor is deleted: the object owns a mutex.
    CustomVStabiliser(const CustomVStabiliser&) = delete;

    /// The move constructor is deleted: the object owns a mutex.
    CustomVStabiliser(CustomVStabiliser&&) = delete;

    /// The copy assignment operator is deleted: the object owns a mutex.
    CustomVStabiliser& operator=(const CustomVStabiliser&) = delete;

    /// The move assignment operator is deleted: the object owns a mutex.
    CustomVStabiliser& operator=(CustomVStabiliser&&) = delete;

    /// Get the version of the video stabiliser.
    [[nodiscard]] static std::string getVersion();

    /// Initialize the video stabiliser with a set of params.
    [[nodiscard]] bool initVStabiliser(
            const VStabiliserParams& params) override;

    /// Set the value of a param.
    [[nodiscard]] bool setParam(VStabiliserParam id, float value) override;

    /// Get the value of a param.
    [[nodiscard]] float getParam(VStabiliserParam id) override;

    /// Get all params.
    void getParams(VStabiliserParams& params) override;

    /// Execute a command.
    [[nodiscard]] bool executeCommand(
            VStabiliserCommand id, float value = 0.0f) override;

    /// Stabilise a video frame.
    [[nodiscard]] bool stabilise(Frame& src, Frame& dst) override;

    /// Get the offsets of the last processed video frame.
    void getOffsets(float& dX, float& dY, float& dA) override;

    /// Decode a command and execute it.
    [[nodiscard]] bool decodeAndExecuteCommand(
            uint8_t* data, int32_t size) override;
};
```



# Example

The example initializes the video stabiliser **CustomVStabiliser** and controls it with the methods of the **VStabiliser** class: it sets a parameter and processes a video frame, and then it does the same with encoded data as a program on another computer does. The file **example/main.cpp**:

```cpp
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include "CustomVStabiliser.h"
#include "Frame.h"
#include "VStabiliser.h"



namespace
{
/// Size of an encoded command, bytes.
constexpr size_t COMMAND_SIZE{11U};
/// Size of the buffer for the encoded params, bytes.
constexpr size_t BUFFER_SIZE{96U};
/// Width of the video frame in the example, pixels.
constexpr int32_t FRAME_WIDTH{640};
/// Height of the video frame in the example, pixels.
constexpr int32_t FRAME_HEIGHT{480};
/// Maximum horizontal shift of the image in the example, pixels.
constexpr float X_OFFSET_LIMIT{100.0f};
/// Value which is not valid: the maximum shift cannot be negative.
constexpr float NOT_VALID_LIMIT{-1.0f};
/// Smoothing coefficient in the example.
constexpr float FILTER_COEFF{0.5f};



/// Stabilise a video frame in the same program. Returns true if all calls
/// succeeded.
[[nodiscard]] bool stabiliseFrame(rapidpixel::VStabiliser& stabiliser)
{
    // Set a param. Every call that can fail is checked.
    using rapidpixel::VStabiliserParam;
    if (!stabiliser.setParam(VStabiliserParam::X_OFFSET_LIMIT, X_OFFSET_LIMIT))
    {
        std::cerr << "Can't set maximum horizontal shift" << std::endl;
        return false;
    }

    // A value outside of the valid range is rejected.
    if (stabiliser.setParam(VStabiliserParam::X_OFFSET_LIMIT, NOT_VALID_LIMIT))
    {
        std::cerr << "Not valid value was accepted" << std::endl;
        return false;
    }
    std::cout << "Maximum horizontal shift: "
              << stabiliser.getParam(VStabiliserParam::X_OFFSET_LIMIT)
              << std::endl;

    // Stabilise a video frame. A real program gets the video frames from a
    // camera.
    rapidpixel::Frame source{FRAME_WIDTH, FRAME_HEIGHT,
                             rapidpixel::Fourcc::NV12};
    rapidpixel::Frame result{};
    if (!stabiliser.stabilise(source, result))
    {
        std::cerr << "Can't process video frame" << std::endl;
        return false;
    }
    float dX{0.0f};
    float dY{0.0f};
    float dA{0.0f};
    stabiliser.getOffsets(dX, dY, dA);
    std::cout << "Video frame " << result.width << "x" << result.height
              << ", offsets: " << dX << ", " << dY << ", " << dA << std::endl;

    return true;
}



/// Control the video stabiliser from another computer: a command and the params
/// are sent as data. Returns true if all calls succeeded.
[[nodiscard]] bool controlRemoteStabiliser(rapidpixel::VStabiliser& stabiliser)
{
    // The control program encodes a command which sets a param.
    std::array<uint8_t, COMMAND_SIZE> command{};
    int32_t commandSize{0};
    rapidpixel::VStabiliser::encodeSetParamCommand(
            command.data(), commandSize,
            rapidpixel::VStabiliserParam::X_FILTER_COEFF, FILTER_COEFF);

    // The program with the video stabiliser decodes and executes it.
    if (!stabiliser.decodeAndExecuteCommand(command.data(), commandSize))
    {
        std::cerr << "Can't execute command" << std::endl;
        return false;
    }

    // It sends the params back. Only the selected fields are encoded: a
    // default mask excludes the instant offsets.
    rapidpixel::VStabiliserParams params{};
    stabiliser.getParams(params);
    rapidpixel::VStabiliserParamsMask mask{};
    std::array<uint8_t, BUFFER_SIZE> buffer{};
    int32_t size{0};
    if (!params.encode(buffer.data(), static_cast<int32_t>(buffer.size()),
                       size, &mask))
    {
        std::cerr << "Can't encode params" << std::endl;
        return false;
    }
    std::cout << "Encoded params size: " << size << " bytes" << std::endl;

    // The control program decodes the params.
    rapidpixel::VStabiliserParams receivedParams{};
    if (!receivedParams.decode(buffer.data(), size))
    {
        std::cerr << "Can't decode params" << std::endl;
        return false;
    }
    std::cout << "Horizontal smoothing coefficient: "
              << receivedParams.xFilterCoeff << std::endl;

    return true;
}



/// Run the example. Returns true if all calls of the library succeeded.
[[nodiscard]] bool runExample()
{
    std::cout << "VStabiliser v" << rapidpixel::VStabiliser::getVersion()
              << std::endl;
    std::cout << "CustomVStabiliser v"
              << rapidpixel::CustomVStabiliser::getVersion() << std::endl;

    // A program uses every video stabiliser through the interface class: only
    // this line depends on the video stabiliser.
    const std::unique_ptr<rapidpixel::VStabiliser> stabiliser{
        std::make_unique<rapidpixel::CustomVStabiliser>()};
    const rapidpixel::VStabiliserParams params{};
    if (!stabiliser->initVStabiliser(params))
    {
        std::cerr << "Can't initialize video stabiliser" << std::endl;
        return false;
    }

    bool result{stabiliseFrame(*stabiliser)};
    if (result)
    {
        result = controlRemoteStabiliser(*stabiliser);
    }

    return result;
}



/// Run the application and report an exception. Returns true if the example
/// finished without an error.
[[nodiscard]] bool run()
{
    bool result{false};
    try
    {
        result = runExample();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Exception: " << error.what() << std::endl;
    }
    return result;
}
}



int main()
{
    // No exception leaves main(): an error is reported by the exit code.
    try
    {
        return run() ? 0 : 1;
    }
    catch (...)
    {
        return 1;
    }
}
```

Console output:

```bash
VStabiliser v2.6.3
CustomVStabiliser v1.0.1
Maximum horizontal shift: 100
Video frame 640x480, offsets: 0, 0, 0
Encoded params size: 84 bytes
Horizontal smoothing coefficient: 0.5
```
