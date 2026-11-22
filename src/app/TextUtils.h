#pragma once
#include <Arduino.h>

namespace TextUtils {
  String semAcentos(String s);   // troca á, ã, ç etc. por letras simples
  String escapaHtml(String s);   // protege <, >, &, " para uso em HTML
}