#ifndef GAMEIDS_SOCIALLINKIDS_H
#define GAMEIDS_SOCIALLINKIDS_H

/* Social link id: the index of the 30-slot per-link arrays of DatSocialLinkBlock (rank, points, dates ...), of
 * gDatSocialLinkArcana (the arcana of each id), gDatSocialLinkAvailability and the flag banks datSocialLinkHasPendingFlag
 * and friends index with it (`flag + socialLink`).
 *
 * The names are the community's id table (Amicitia wiki, Persona 3/Social Links: https://amicitia.miraheze.org/wiki/Persona_3/Social_Links);
 * its blank rows 2, 3 and 15 (and 20, "Koromaru (unused)") are named by what the executable's own arcana table says about
 * them: gDatSocialLinkArcana[2] = Priestess, [3] = Empress, [15] = Justice, [20] = Strength, the arcanas that Fuuka / Mitsuru
 * / Chihiro / Yuko take at 7, 8, 11 and 10. The arcana of every other id is that of the person (SEES = Fool, Kenji = Magician,
 * Yukari = Lovers, Hidetoshi = Emperor, the old couple = Hierophant, Aigis = Aeon, Kazushi (three clubs) = Chariot, Maya = Hermit,
 * Keisuke (three) = Fortune, Maiko = Hanged Man, Pharos = Death, Bebe = Temperance, Tanaka = Devil, Mutatsu = Tower,
 * Mamoru = Star, Nozomi = Moon, Akinari = Sun, the Nyx Annihilation Team = Judgment). */
typedef enum
{
    SOCIAL_LINK_NONE = -1,
    SOCIAL_LINK_SEES,
    SOCIAL_LINK_KENJI,
    SOCIAL_LINK_UNUSED_PRIESTESS,  /* 2: unnamed in the community table; the arcana table gives Priestess */
    SOCIAL_LINK_UNUSED_EMPRESS,    /* 3: Empress */
    SOCIAL_LINK_HIDETOSHI,
    SOCIAL_LINK_OLD_COUPLE,
    SOCIAL_LINK_YUKARI,
    SOCIAL_LINK_FUUKA,
    SOCIAL_LINK_MITSURU,
    SOCIAL_LINK_AIGIS,
    SOCIAL_LINK_YUKO,
    SOCIAL_LINK_CHIHIRO,
    SOCIAL_LINK_KAZUSHI_TRACK,
    SOCIAL_LINK_KAZUSHI_KENDO,
    SOCIAL_LINK_KAZUSHI_SWIM,
    SOCIAL_LINK_UNUSED_JUSTICE,    /* 15: Justice */
    SOCIAL_LINK_MAYA,
    SOCIAL_LINK_KEISUKE_PHOTO,
    SOCIAL_LINK_KEISUKE_ART,
    SOCIAL_LINK_KEISUKE_MUSIC,
    SOCIAL_LINK_KOROMARU_UNUSED,   /* 20: "Koromaru (unused)" in the community table; Strength */
    SOCIAL_LINK_MAIKO,
    SOCIAL_LINK_PHAROS,
    SOCIAL_LINK_BEBE,
    SOCIAL_LINK_TANAKA,
    SOCIAL_LINK_MUTATSU,
    SOCIAL_LINK_MAMORU,
    SOCIAL_LINK_NOZOMI,
    SOCIAL_LINK_AKINARI,
    SOCIAL_LINK_NYX_TEAM,
    SOCIAL_LINK_COUNT              /* 30: the length of every per-link array */
} PlayerSocialLink;

#endif
