const std = @import("std");

pub fn build(b: *std.Build) void {
    const optimize = b.standardOptimizeOption(.{});

    const lib = b.addExecutable(.{
        .name = "cart",
        .root_source_file = b.path("src/main.zig"),
        .target = b.resolveTargetQuery(.{
            .cpu_arch = .wasm32,
            .os_tag = .freestanding,
        }),
        .optimize = optimize,
    });

    lib.entry = .disabled;
    lib.root_module.export_symbol_names = &.{ "start", "update", "getFamicomMode" };
    lib.import_memory = true;
    lib.initial_memory = 131072;  // 128KB (2 pages)
    lib.max_memory = 131072;      // 128KB (2 pages)
    // NOTE: For Famicom mode (256x240), framebuffer ends at 160 + 15360 = 15520
    // Standard WASM-4 (160x160) framebuffer ends at 160 + 6400 = 6560
    // Use 16384 for Famicom mode compatibility
    lib.global_base = 16384;
    lib.stack_size = 8192;

    b.installArtifact(lib);
}
