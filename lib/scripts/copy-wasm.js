// Copies the WebAssembly build (lib/src/wasm/jp2.js) next to the compiled TypeScript.
const fs = require('fs')
const path = require('path')

const source = path.join(__dirname, '..', 'src', 'wasm', 'jp2.js')
const target = path.join(__dirname, '..', 'build', 'wasm', 'jp2.js')

if (!fs.existsSync(source)) {
  console.error(
    `Missing ${path.relative(process.cwd(), source)}. Run "yarn build:wasm" first (needs Emscripten or Docker).`,
  )
  process.exit(1)
}

fs.mkdirSync(path.dirname(target), { recursive: true })
fs.copyFileSync(source, target)
console.log(`Copied WebAssembly module to ${path.relative(process.cwd(), target)}`)
