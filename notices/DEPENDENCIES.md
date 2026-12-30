# Orbit runtime dependencies

Orbit dynamically links Qt 6.10.2 (Qt Core, GUI, QML, Quick, Controls, dialogs and accompanying plugins), copyright The Qt Company Ltd and contributors. See the included LGPL 3 and GPL 3 texts. Qt source archives are available at https://download.qt.io/archive/qt/6.10/6.10.2/submodules/ . The application uses unmodified dynamic libraries which can be replaced with compatible builds.

The CPU distribution of PyTorch 2.11.0 includes LibTorch, ATen, c10 and dependencies. See the bundled PyTorch license and notices. Source is available at https://github.com/pytorch/pytorch/tree/v2.11.0 .

The Windows build also uses the Microsoft Visual C++ x64 redistributable runtime, Direct3D shader components, and the OpenMP and libuv dependencies supplied with the CPU runtime. Retain this folder with the executable.

This is a local test build. Review redistribution requirements for the selected runtime files before publishing binaries.
