import { readdir, readFile, writeFile } from "node:fs/promises";
import { join } from "node:path";

const outputDir = join(process.cwd(), "dist", "client");
const files = await readdir(outputDir);

for (const file of files.filter((name) => name.endsWith(".html"))) {
  const path = join(outputDir, file);
  const html = await readFile(path, "utf8");
  const fixed = html
    .replaceAll('href="/assets/', 'href="./assets/')
    .replaceAll('src="/assets/', 'src="./assets/')
    .replaceAll('import("/assets/', 'import("./assets/')
    .replaceAll('href="/favicon.svg"', 'href="./favicon.svg"');
  await writeFile(path, fixed);
}
