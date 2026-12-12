import commonjs from "@rollup/plugin-commonjs";
import nodeResolve from "@rollup/plugin-node-resolve";
export default {
	input: "src/plugin.js",
	output: { file: "com.tinito.volvodim.sdPlugin/bin/plugin.js", format: "es" },
	plugins: [nodeResolve({ browser: false, exportConditions: ["node"], preferBuiltins: true }), commonjs(),
		{ name: "pkg", generateBundle() { this.emitFile({ fileName: "package.json", source: '{ "type": "module" }', type: "asset" }); } }],
};
