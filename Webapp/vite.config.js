import { defineConfig } from "vite";
import preact from "@preact/preset-vite";

export default defineConfig({
  plugins: [preact()],

  build: {
    outDir: "web_root",
    emptyOutDir: true,

    // 👇 Flatten output (no assets folder)
    assetsDir: "",

    // 👇 Keep hashes (recommended)
    rollupOptions: {
      output: {
        entryFileNames: "app-[hash].js",
        chunkFileNames: "chunk-[hash].js",
        assetFileNames: "asset-[hash][extname]",
        manualChunks: undefined,
      },
    },

    // 👇 Reduce size
    minify: "esbuild", // fastest + good compression
    target: "es2017", // safe baseline, adjust if needed
    //minify:false,

    // 👇 Remove junk
    sourcemap: false,
    reportCompressedSize: false,

    // 👇 Inline small assets (reduces file count)
    assetsInlineLimit: 4096, // 4KB (tweak as needed)

    // 👇 Avoid large chunk splitting (simpler FS)
    cssCodeSplit: false,
  },

  server: {
    historyApiFallback: true,
  },
});
