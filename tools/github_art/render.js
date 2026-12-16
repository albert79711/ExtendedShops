// Renders the pages tools/gen_github_art.py wrote: node render.js <jobs.json>
// jobs.json: [{ "html": absolute path, "out": absolute path (.jpg or .png), "width": px, "height": px or 0 for the
// whole page, "scale": device pixels per CSS pixel }]. One browser for all of them; waits for the fonts.
const fs = require('fs');
const { chromium } = require('playwright');

(async () => {
  const jobs = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  const browser = await chromium.launch();
  for (const job of jobs) {
    const page = await browser.newPage({ viewport: { width: job.width, height: job.height || 800 }, deviceScaleFactor: job.scale || 1 });
    await page.goto('file://' + job.html);
    await page.evaluate(() => document.fonts.ready);
    await page.waitForLoadState('networkidle');
    const jpeg = job.out.endsWith('.jpg');
    await page.screenshot({ path: job.out, fullPage: !job.height, type: jpeg ? 'jpeg' : 'png', quality: jpeg ? 90 : undefined,
                            omitBackground: !jpeg });
    await page.close();
    console.log(job.out);
  }
  await browser.close();
})();
