# Анимация сворачивания: источник и изменения

The animation curves and the classic funnel come from the Windhawk mod
`macos-minimize-animation.wh.cpp` 3.1.2 by Abdullah Masood (MIT); its modern
genie engine was ported from Potassiumuncher.

MIT License

Copyright (c) Abdullah Masood and Potassiumuncher

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Отличия от исходного мода: вместо шести перехватов функций используются события
Windows CBT, движок Windhawk не входит. Сетка 20×20, интерполяция и маска углов
рисуются через Direct2D. Если окно нельзя захватить или кадр не готов вовремя,
Windows сворачивает его обычным способом.

Исходные записи автора лежат в ветке `main` этого репозитория.
