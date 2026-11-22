#include "TextUtils.h"

namespace TextUtils {

String semAcentos(String s) {
  const char* de[] = {
    "á","à","â","ã","ä","é","è","ê","ë","í","ì","î","ï",
    "ó","ò","ô","õ","ö","ú","ù","û","ü","ç","ñ",
    "Á","À","Â","Ã","Ä","É","È","Ê","Ë","Í","Ì","Î","Ï",
    "Ó","Ò","Ô","Õ","Ö","Ú","Ù","Û","Ü","Ç","Ñ"
  };
  const char* para[] = {
    "a","a","a","a","a","e","e","e","e","i","i","i","i",
    "o","o","o","o","o","u","u","u","u","c","n",
    "A","A","A","A","A","E","E","E","E","I","I","I","I",
    "O","O","O","O","O","U","U","U","U","C","N"
  };
  for (int i = 0; i < 48; i++) s.replace(de[i], para[i]);
  return s;
}

String escapaHtml(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  s.replace("\"", "&quot;");
  return s;
}

}  // namespace TextUtils