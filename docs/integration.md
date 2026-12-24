# Tool integration contract

Compile `src/tools.cpp` as C++17 with exceptions. Add `include` and the parent directory of `nlohmann/json.hpp` (3.12) to the include path. Import `vey/tools.h`. Call `vey_tools` with a NUL-terminated UTF-8 JSON object. Copy and free each reply with `vey_tools_free`. A null pointer means allocation failed. Every reply contains `ok`. Errors contain `error: {code, message}`. The library does not connect to servers, store credentials or execute tools.

## Select a working set

```json
{
  "op":"select",
  "query":"Check tomorrow’s calendar.",
  "limit":4,
  "tools":[
    {
      "name":"calendar_list",
      "description":"List calendar events for a day.",
      "inputSchema":{"type":"object","properties":{"day":{"type":"string"}},"required":["day"]},
      "keywords":["日历","予定"],
      "pinned":true
    }
  ]
}
```

Send the returned `tools` array of `{name,description,inputSchema}` objects to the provider adapter. Keep `bindings` locally for dispatch. Each binding is keyed by exposed tool name and records `source`, `name` (original server name), and `index` in the original catalog. `skipped` records invalid or duplicate definitions. `deferred` counts eligible definitions left out. An empty query lists a page in deterministic order. With a query, only relevant or pinned tools are selected unless `fill:true`. The default limit is eight. Each tool may include `source`, `keywords` (a string array), `enabled` and `pinned`. Assign a stable source per server. Host authorization decides what reaches this call. Never accept user preferences such as `pinned` from an untrusted server. A catalog without a source is treated as local. Use `op:"catalog"` for built-in descriptors and add only the functions actually implemented on the device.

### Optional built-in action matching

Add `"builtin_intents": true` to the top-level `select` request after filtering the catalog to the host's enabled and usable actions. Leave it out to preserve the previous ranking. Only four unqualified names are affected. The option uses the first 4,096 UTF-8 bytes of the query and makes no model or network request. Keep `fill` off if a zero score should defer a tool.

| Name | Example input | Intended offer |
| --- | --- | --- |
| `image_generate` | “Draw a square landscape.” | Only the still-image operation |
| `video_generate` | “Create an illustration and a separate silent clip.” | Both available media operations |
| `web_search` | “Look up the opening hours online.” | Search |
| `page_read` | “Summarize https://example.org/article” | Read a supplied link |

Entries with a nonempty `source` keep the original ranking. Reserve empty source for trusted host operations. An untrusted server must never choose its own namespace, enabled flag or priority. The host's pins and fill policy still apply. An absent tool is never fabricated. The local rules attempt to handle instructions involving several deliverables, negations, quoted commands, and wording requests. Ambiguous requests can match incorrectly or omit a needed definition. Provide manual controls and present the destination and actual arguments before sending material to a new service. Tool selection cannot enforce a privacy policy, authorize a spend or establish completion.

For packaging, keep `src/intent.hpp` next to `src/tools.cpp`. The exported C header and function signatures are unchanged. See [held-out tests and timings](../tests/selection/README.md).

## Validate a call

Pass `{"op":"validate","tools":[...],"name":"calendar_list","arguments":{"day":"2026-12-25"}}` with the selected tools. Arguments may also be a JSON string encoding an object. Success returns `name` and the parsed `arguments`. Check `partial` before automatic execution. It marks schema constraints outside the supported subset. Fully validate those in the host or obtain explicit review. This step checks structure, not authorization. Apply the host's per-tool access policy independently. Treat external annotations as hints only.

## MCP over HTTP or stdio

- `{"op":"rpc","id":1,"method":"server/discover"}` returns `body` and `headers` for a 2026-07-28 request. POST the single JSON body to the configured endpoint with those headers plus the credential for that origin only. Use `body` alone for stdio. Do not print credentials or header values.
- `{"op":"rpc","id":2,"method":"tools/list","params":{"cursor":"…"}}` requests a page. Omit the cursor on the first request. Apply the returned `nextCursor` until absent. Bound page count, reject repeated cursors and scope caches by endpoint and authorization. `{"op":"rpc","id":3,"method":"tools/call","params":{"name":"calendar_list","arguments":{"day":"2026-12-25"}},"inputSchema":{...}}` builds a call using the original server name and schema. Validate first, then resolve the binding. Header annotations are honored on modern HTTP requests.
- `{"op":"reply","id":2,"method":"tools/list","data":{...}}` accepts a JSON-RPC response object, its JSON string, or a complete SSE body. It checks correlation, rejects malformed replies, and extracts `tools`, `nextCursor` or `content`, `text`, `isError` as appropriate. A tool execution error is data with `isError:true`. Protocol errors return `ok:false` with `rpc_code`. For discovery or initialization inspect `result`. Do not dispatch server-initiated requests through this decoder.
- For a known legacy peer, first send `{"op":"rpc","version":"2025-11-25","id":1,"method":"initialize"}`. Confirm the returned `result.protocolVersion` and tools capability. Send `{"op":"rpc","version":"2025-11-25","method":"notifications/initialized"}`, expecting HTTP 202. Use the negotiated `version` in subsequent operations. The host forwards any assigned `Mcp-Session-Id` only to that connection. Also supports the tools subset of `2025-06-18` and `2025-03-26`. Fall back on a failed discovery probe according to the transport specification. Never retry a mutating call after an ambiguous network failure.

### Reusing a list

The [2026-07-28 caching contract](https://modelcontextprotocol.io/specification/2026-07-28/server/utilities/caching) applies per page. The reply adapter returns `ttlMs` and `cacheScope` next to the sanitized list, outside each tool definition. It caps the lifetime at five minutes. A missing, malformed or nonpositive lifetime or unknown scope produces zero and a private scope. The SDK itself holds no cache.

A host may use a shorter lifetime and treat every list as private. Key it by origin, account or credential revision, protocol revision, method and parameters, including the exact cursor. A complete traversal can be reused only while all of its pages remain fresh. Discard the list after an applicable change notification or a change in permissions. Do not cache intermediate input requests, calls, results, credentials, or legacy session handles. Expiry does not schedule a background refresh. A cache hit does not grant permission to execute the tool.

## Incremental dispatch

Create one `vey_tool_stream_open` handle per model response with options `{"incremental":false}`. A null handle means invalid options or an allocation failure. Send normalized JSON events to `vey_tool_stream_push`. Every reply is another owned JSON string. Free it with `vey_tools_free`, then close the handle with `vey_tool_stream_close` when done. Serialize writes to a handle.

```json
{"event":"delta","index":0,"id":"a","name":"calendar_list","arguments":"{\"day\":"}
{"event":"delta","index":0,"arguments":"\"2026-12-25\"}"}
{"event":"complete","index":0}
{"event":"finish"}
```

`ready` contains zero or more `{id,name,arguments}` objects. With the default settings the SDK releases nothing before `finish`. With `incremental:true` it releases only a validated JSON object after an explicit provider boundary (`complete`). Do not use balanced braces as that boundary. `finish` closes any remaining calls in index order. `complete` can carry the full final `arguments` object or JSON string instead of deltas. `{"event":"cancel"}` discards unissued calls. A failed or cancelled stream cannot be resumed. After release, validate each call against the selected catalog, authorize it, and deduplicate by response ID plus call ID in a persistent host ledger. Defer non-idempotent effects until response success. Never use an aborted stream's partial transcript for a new model request.

## Local execution

Call `op:"local"` explicitly after authorization. The SDK accepts only the operations below. The top-level `max_bytes` output limit defaults to 16,384 bytes and accepts 128 through 1,048,576. The total input request remains bounded at 8 MiB. Responses always contain `text` on success.

| Tool name | Host-supplied arguments | Output |
| --- | --- | --- |
| `calculate` | `{"expression":"(32 + 8) * 15%"}` | `value` and printable `text` |
| `page_read` | `{"html":"<article>Hello</article>"}` | Plain text plus `truncated` |
| `document_find` | `{"text":"Page text here","query":"page","limit":3}` | Ranked `passages` with UTF-8 byte offsets and text |

The built-in catalog exposes `url` or `query` to the model. The host resolves the authorized document or fetches the selected page, then supplies its actual text directly to the local operation. Enforce destination policy, redirects, timeouts and response size before buffering. Keep supplied document data out of model-authored arguments. The extractor handles common entities, block breaks and hidden sections. It does not run JavaScript or implement a full browser DOM. Display its result as inert text. Never render it as HTML.

The calculator accepts decimal and exponent notation, parentheses, unary signs, addition, subtraction, multiplication, division, right-associative powers, postfix percent, `abs`, `sqrt`, `pi` and `e`. It uses floating-point arithmetic. Use a dedicated decimal implementation for exact accounting.

Search considers overlapping passages, matches literal phrases and shared terms, and returns up to ten excerpts. Store the original attachment separately and use byte offsets only against that exact UTF-8 text. No PDF or archive parser runs inside this library.
