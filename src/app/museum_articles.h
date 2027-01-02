/* SPDX-License-Identifier: ISC */
#ifndef PLZ_MUSEUM_ARTICLES_H
#define PLZ_MUSEUM_ARTICLES_H
/* Returns immutable original ASCII narrative, or NULL for summary fallback.
 * No links are opened; the caller owns pagination and displays the record citation. */
const char *plz_museum_article(const char *exhibit_id);
#endif
