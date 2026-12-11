// SPDX-License-Identifier: MIT
import { parseCommandLine, parseProtocolResponse } from "./protocol.mjs";

// The hub has a 320-byte reply buffer. Allow for CRLF on each line.
const MAX_RESPONSE_BYTES = 640;
const COMMAND_TIMEOUT_MS = 4000;
const RELAY_TIMEOUT_MS = 3000;
const RELAY_READS = new Map([["GET_RING_SETTINGS", 4], ["GET_RING_DIAGNOSTICS", 2]]);

// The protocol has no request IDs. Once a frame is lost we must close the
// connection before another command can be issued.
export class SerialSession {
    #reader;
    #writer;
    #pending = null;
    #closed = false;
    #onLine;
    #onClose;

    constructor(port, onLine, onClose) {
        this.port = port;
        this.#onLine = onLine;
        this.#onClose = onClose;
        this.#reader = port.readable.getReader();
        try {
            this.#writer = port.writable.getWriter();
        } catch (error) {
            this.#reader.releaseLock();
            throw error;
        }
        this.#read().catch((error) => this.close(error));
    }

    async send(command) {
        if (this.#closed) throw new Error("Serial connection closed.");
        if (this.#pending) throw new Error("Another command is still in progress.");
        const { name } = parseCommandLine(command);
        const line = command.trim();
        const timeout = COMMAND_TIMEOUT_MS + (RELAY_READS.get(name) ?? 0) * RELAY_TIMEOUT_MS;
        this.#onLine("out", line);
        return new Promise((resolve, reject) => {
            const timer = setTimeout(() => {
                this.close(new Error(`No reply to ${name}. Reconnect and check the hub before retrying.`));
            }, timeout);
            this.#pending = { resolve, reject, timer, text: "" };
            this.#writer.write(new TextEncoder().encode(line + "\n"))
                .catch((error) => this.close(error));
        });
    }

    async #read() {
        let line = "";
        while (!this.#closed) {
            const { value, done } = await this.#reader.read();
            if (this.#closed) return;
            if (done) throw new Error("The hub closed the serial connection.");
            for (const byte of value) {
                const request = this.#pending;
                if (!request) throw new Error("Unexpected serial data from the hub.");
                if (request.text.length + line.length >= MAX_RESPONSE_BYTES) {
                    throw new Error("Hub response exceeds the protocol limit.");
                }
                if (byte !== 10) {
                    if ((byte < 32 && byte !== 13) || byte > 126 || line.endsWith("\r")) {
                        throw new Error("Invalid character in hub response.");
                    }
                    line += String.fromCharCode(byte);
                    continue;
                }
                request.text += line + "\n";
                line = line.replace(/\r$/, "");
                this.#onLine("in", line);
                if (!line.startsWith("+ ")) {
                    const response = parseProtocolResponse(request.text);
                    clearTimeout(request.timer);
                    this.#pending = null;
                    request.resolve(response);
                }
                line = "";
            }
        }
    }

    async close(error) {
        if (this.#closed) return;
        this.#closed = true;
        if (this.#pending) {
            clearTimeout(this.#pending.timer);
            this.#pending.reject(error ?? new Error("Disconnected by user."));
            this.#pending = null;
        }
        this.#onClose(error);
        // Both streams can already be in an error state on physical removal.
        const results = await Promise.allSettled([this.#reader.cancel(), this.#writer.abort()]);
        this.#reader.releaseLock();
        this.#writer.releaseLock();
        try {
            await this.port.close();
        } catch (cause) {
            console.warn("Serial port close failed", cause);
        }
        for (const result of results) {
            if (result.status === "rejected") console.warn("Serial stream cleanup failed", result.reason);
        }
    }
}
