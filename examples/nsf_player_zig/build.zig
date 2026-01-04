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
    lib.initial_memory = 131072;  // 128KB
    lib.max_memory = 131072;      // 128KB
    lib.global_base = 16384; // Famicom mode requires 16384+
    lib.stack_size = 8192;

    b.installArtifact(lib);

    // Run step for convenience
    const run_cmd = b.addSystemCommand(&.{ "w4", "run", "zig-out/bin/cart.wasm" });
    run_cmd.step.dependOn(b.getInstallStep());
    const run_step = b.step("run", "Run with w4");
    run_step.dependOn(&run_cmd.step);
}
