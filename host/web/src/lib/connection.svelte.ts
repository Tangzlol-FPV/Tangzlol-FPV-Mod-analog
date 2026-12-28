// The little the layout needs to know about the connection (the firmware warning on every
// page); app.svelte.ts and the demo set it. `build`: the build the goggles run when it is not the
// known build of the version they reported (contract.ts buildMismatch).
import type { FirmwareInfo } from "#core/contract.ts";

export const connection = $state<{ connected: boolean; fw: FirmwareInfo | null; build: string | null }>({ connected: false, fw: null, build: null });
