// Silly Engine
// Copyright (c) 2026 SillyCatDevelopment.
// Created by Murder.
//
// This file is part of Silly Engine, licensed under the GNU GPL v3 or later
// with additional terms. See the LICENSE and NOTICE files for details.

// The main module file. It puts all the partitions together, so other files
// only need `import sillyengine.core;` to get everything.
// When you add a new partition, add an `export import :name;` line here.

export module sillyengine.core;

export import :board;
export import :types;
export import :moves;
export import :attacks;
