// Tangzlol-FPV Mod: the prerendered pages carry this edition's language (app.html says "th").
import { SITE_LANG } from "#web/site.ts";

type Resolve = (event: unknown, opts: { transformPageChunk: (input: { html: string }) => string }) => Response | Promise<Response>;

export const handle = ({ event, resolve }: { event: unknown; resolve: Resolve }) =>
  resolve(event, { transformPageChunk: ({ html }) => html.replace('<html lang="th">', `<html lang="${SITE_LANG}">`) });
