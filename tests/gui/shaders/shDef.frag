// Вершинный шейдер
// #version 110
// attribute vec3 pos;
// attribute vec4 color;
// varying vec4 vColor;
// uniform mat4 uMVP;
// //"varying vec2 vTexCoord;
// void main(){ gl_Position = uMVP * vec4(pos, 1.0); vColor = color; }; //vTexCoord = pos.xy;

// Фрагментный шейдер
#version 110
varying vec4 vColor; // Цвет от вершин (интерполированный)
//uniform vec4 uBaseColor; // Базовый цвет из glUniform4f
//varying vec2 vTexCoord;
void main(){ gl_FragColor = vColor; }; //gl_FragColor = vColor * uBaseColor;