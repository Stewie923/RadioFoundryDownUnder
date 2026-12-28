// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors

import test from "node:test";
import assert from "node:assert/strict";
import { sha256 } from "../static/js/flasher/bytes.js";
import { loadDownUnderRelease } from "../static/js/flasher/downunder-release.js";

const board = {
	id: "test", name: "Test radio", debuglink_names: ["Test radio"], app_base: 0x1000, flash_end: 0x2000,
	protected: [], codec: { id: "test", windows: [] },
};
const other = { ...board, id: "other", name: "Other radio", debuglink_names: ["Other radio"] };
const fb = { manifest_format: "rfoundry-release/1", boards: { test: board, other }, magic: "stock" };

test("loads the selected image and refuses a bad checksum or a different model", async (t) => {
	const image = Uint8Array.of(1, 2, 3, 4);
	const entry = { version: "v0.5.10", prerelease: false, sha256: await sha256(image), board: board.id };
	const fetch = t.mock.method(globalThis, "fetch", async () => new Response(image));
	const firmware = await loadDownUnderRelease("../", entry, fb, board);
	assert.equal(fetch.mock.calls[0].arguments[0], "../downunder-firmware/v0.5.10/rfoundry_test.bin");
	assert.equal(firmware.manifest.version, "v0.5.10");
	assert.deepEqual(firmware.image, image);
	await assert.rejects(loadDownUnderRelease("../", { ...entry, sha256: "0".repeat(64) }, fb, board), /SHA-256/);
	await assert.rejects(loadDownUnderRelease("../", entry, fb, other));
	assert.equal(fetch.mock.calls.length, 2);

	const wrongImage = new TextEncoder().encode("Other radio\0");
	fetch.mock.mockImplementationOnce(async () => new Response(wrongImage));
	await assert.rejects(loadDownUnderRelease("../", { ...entry, sha256: await sha256(wrongImage) }, fb, board),
		/this image is for the Other radio/);
});
