// SPDX-License-Identifier: GPL-2.0-or-later
// bbport: BB_WRITE_LOG=1 — a ring of the writes the GPU emulation makes to guest memory (fences,
// WriteData, buffer and image downloads), dumped when the guest faults: which of them landed
// where the guest's data got corrupted. Diagnostic only.
#pragma once

#include <cstdint>

namespace BbWriteLog {
enum Source : std::uint32_t { Backing, WriteData, Fence, FenceIntent, WriteDataIntent, EosIntent };
bool Enabled();
/// BB_WRITE_LOG=1: at the write itself (changes the timing of those writes).
void Note(std::uint64_t address, const void* data, std::uint64_t size, Source source);
/// BB_WRITE_LOG=2: where the GPU command thread decodes a fence or WriteData, off the write
/// path (the address and value it will write later).
void NoteIntent(std::uint64_t address, const void* data, std::uint64_t size, Source source);
}  // namespace BbWriteLog

namespace BbWriteLog {
/// sotc-android: NoteHostWrite events (WriteData, constant dumps, buffers bound for GPU writes, CPU
/// write faults), in a ring of their own: they are many and carry no data.
void Mark(std::uint64_t address, std::uint64_t size, std::uint32_t source, std::uint64_t extra);
}  // namespace BbWriteLog

extern "C" void bbgpu_dump_guest_writes(void* ucontext);
