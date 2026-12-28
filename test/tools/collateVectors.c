//
// FILE            collateVectors.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// collateVectors - writes test/corCollateVectors.h: words in the order ICU gives them, corCollateTest's reference
//
//   gcc -o /tmp/collateVectors test/tools/collateVectors.c -licui18n -licuuc && /tmp/collateVectors > test/corCollateVectors.h
//
// By hand, when words or collations are added: the test itself needs no ICU. Words that ICU holds equal are in strcmp's
// order, as corCollate has them.
//
#include <stdio.h>                      // printf
#include <stdlib.h>                     // qsort, exit
#include <string.h>                     // strcmp

#include <unicode/ucol.h>               // ucol_*
#include <unicode/uloc.h>               // uloc_forLanguageTag
#include <unicode/uversion.h>           // U_ICU_VERSION



static const char* wordV[] =
{
  "", " ", "a", "A", "á", "à", "â", "ä", "Ä", "å", "Å", "æ", "Æ", "ã", "ą", "ā", "ª", "aa", "ab", "Ab", "aB", "AB", "ae", "Ae", "AE", "ad", "af", "äb", "àe",
  "b", "B", "c", "ç", "č", "Č", "ć", "ch", "cz", "d", "ð", "đ", "Đ", "ď", "dz", "e", "é", "è", "ê", "ë", "ę", "Ę", "ě", "ē", "f", "g", "ğ", "h", "ħ",
  "i", "í", "ı", "İ", "ij", "ĳ", "Ĳ", "ik", "j", "k", "ĸ", "q", "l", "ł", "Ł", "ľ", "m", "n", "ñ", "Ñ", "ň", "ŋ", "ŉ", "o", "ó", "ò", "ô", "ö", "Ö", "ő",
  "ø", "Ø", "œ", "Œ", "oe", "Oe", "od", "of", "õ", "º", "p", "r", "ř", "s", "š", "Š", "ß", "ss", "SS", "st", "sr", "ſ", "ş", "t", "th", "Th", "TH", "ti",
  "tg", "þ", "Þ", "ť", "ŧ", "u", "ú", "ü", "Ü", "ű", "ue", "ud", "uf", "ů", "v", "w", "ŵ", "x", "y", "Y", "ý", "ÿ", "z", "Z", "ž", "ż", "ź",
  "0", "1", "2", "9", "10", "11", "100", "01", "001", "¹", "²", "³", "½", "¼", "¾", "a1", "a2", "a10", "a01", "a1b", "a1a", "a10b", "1a", "room 2", "room 10", "Room 2",
  "room-2", "room_2", "room2", "_", "-", ",", ";", ":", "!", "?", ".", "'", "\"", "(", ")", "[", "]", "{", "}", "@", "*", "/", "\\", "&", "#", "%", "`", "^",
  "+", "<", "=", ">", "|", "~", "$", "§", "¶", "·", "°", "©", "®", "±", "µ", "÷", "×", "¤", "¢", "£", "¥", "«", "»", "¿", "¡",
  "cote", "coté", "côte", "côté", "Cote", "COTE", "resume", "résumé", "Resume", "Résumé", "Zürich", "Zurich", "Zuerich", "zürich", "Zug", "Öland", "Oland", "Oslo",
  "Örebro", "Åmål", "Älmhult", "Zebra", "Malmö", "Malmo", "Málaga", "Malaga", "strasse", "straße", "Straße", "straßen", "strasser", "naïve", "naive", "Göbel", "Goebel", "Gobel",
  "Goethe", "Göthe", "Gothe", "Müller", "Mueller", "Muller", "Muffler", "Łódź", "Lodz", "Lódz", "Ångström", "Angstrom", "a b", "ab c", "a-b", "a_b", "abc", "a c"
};

#define WORDS ((int) (sizeof(wordV) / sizeof(wordV[0])))

static UCollator* collP;

static int compare(const void* a, const void* b)
{
  UErrorCode  err = U_ZERO_ERROR;
  const char* aS  = *(const char* const*) a;
  const char* bS  = *(const char* const*) b;
  int         c   = ucol_strcollUTF8(collP, aS, -1, bS, -1, &err);

  if (U_FAILURE(err))
    exit(1);
  return (c != 0) ? c : strcmp(aS, bS);
}

static void vector(const char* name, const char* tag)
{
  UErrorCode err = U_ZERO_ERROR;
  char       locale[128];

  uloc_forLanguageTag(tag, locale, sizeof(locale), NULL, &err);
  collP = ucol_open(locale, &err);
  if (U_FAILURE(err))
  {
    fprintf(stderr, "%s: %s\n", tag, u_errorName(err));
    exit(1);
  }

  qsort(wordV, WORDS, sizeof(wordV[0]), compare);
  ucol_close(collP);

  printf("\nstatic const char* %s[] =    // %s\n{\n", name, tag);
  for (int ix = 0; ix < WORDS; ix++)
  {
    printf("%s\"", (ix % 16 == 0) ? "  " : "");
    for (const char* cP = wordV[ix]; *cP != 0; cP++)
      printf("%s%c", ((*cP == '"') || (*cP == '\\')) ? "\\" : "", *cP);
    printf("\"%s", (ix == WORDS - 1) ? "\n" : (ix % 16 == 15) ? ",\n" : ", ");
  }
  printf("};\n");
}



int main(void)
{
  printf("//\n// FILE            corCollateVectors.h\n//\n// AUTHOR          Ken Zangelin\n//\n// Copyright 2026 Seamware\n// SPDX-License-Identifier: Apache-2.0\n//\n");
  printf("// Words in the order of ICU %s - written by tools/collateVectors.c, not by hand\n//\n", U_ICU_VERSION);

  vector("rootV",      "en");
  vector("swedishV",   "sv-SE");
  vector("phonebookV", "de-u-co-phonebk");
  vector("numericV",   "en-u-kn-true");
  vector("upperV",     "en-u-kf-upper");
  vector("lowerV",     "en-u-kf-lower");

  return 0;
}
