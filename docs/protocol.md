# Draft peripheral protocol

ASCII requests separated by LF, optional CR before LF. Maximum 96 bytes before LF; discard oversized lines until LF. Initial parser recognizes PING, INFO, CLS and PIXEL x y color (coordinates 0..4095, color 0..63). Reject malformed, non-ASCII and out-of-range values. A renderer must additionally clip to its current mode. These commands are parsed and host-tested; transport and renderer dispatch are not implemented.

Future: version/capability negotiation, sequence IDs, binary framing with integrity checks, key/mouse events, bounded queues and backpressure. No arbitrary memory access. Do not expose unauthenticated control over the network.
