// Tangzlol-FPV Mod: the settings panels of the site's own mods are built into its bundle in Thai. For these the English
// edition shows the plain form of their settings (mod.json's own English); the others need what only their panel does.
// SPDX-License-Identifier: AGPL-3.0-or-later
const PLAIN = ["network", "screencast", "themes"];

export const plainForm = (id: string, lang: string): boolean => lang === "en" && PLAIN.includes(id);
