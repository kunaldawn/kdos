# kdos.dev multi-page site — implementation plan

> For agentic workers: executed as a Workflow (ultracode). Steps use `- [ ]`.

**Goal:** turn kdos.dev into a short landing page plus separate pages under a
dropdown menu, with the two books as a headline feature, as `plan.site.md`
describes.

**Architecture:** `script/site/mksite.py` stays the one generator. It reads
`site/home.md`, `site/pages/*.md`, `site/news/*.md` and `site/menu.md`, writes
one `index.html` per page directory into `--out`, README.md from the pages
whose front matter names a README position, and injects the shared top bar
into the two books' HTML when `--out` holds them.

**Tech stack:** Python 3 standard library, hand-written HTML/CSS/JS, headless
Chrome for screenshots, the rig (`kdos-qemu-py`) for the Bone hero shot.

**Spec:** `plan.site.md` (read it first).

## Global constraints

- Every number on a page is read from the tree; an unknown `{{NAME}}` or a
  missing fact stops the run. A release's date lives in `site/news/<tag>.md`.
- Nothing loads from another host (mksite's `check_requests` covers every
  page); no cookies, no analytics.
- Works without JavaScript; menus open by keyboard; reduced motion stops the
  hero cycle and transitions; WCAG AA in all eight accents and Phosphor mode.
- Nothing scrolls sideways at 360 px.
- No commits, no pushes, no GitHub writes, no `make release*`, nothing under
  `build/binhost`, `build/release` or `build/iso-build` is written: a release
  upload is running.
- Hard rules 1, 2 and 10 of CLAUDE.md: docs in the same change, no history,
  terse. Scratch goes in `~/.cache/kdos-portwork/site/`, never `/tmp`.
- README.md is only ever written by `make site`.

## Review focus

1. A `page:` link to a page that is not in README.md: README must get an
   absolute `https://kdos.dev/<slug>/#id`, never a dead `#id`.
2. A page opened at `/download/` (trailing slash) and at `/download/index.html`:
   every relative asset and link resolves from both.
3. The menu with JavaScript off and with keyboard only: every group opens, Esc
   closes it, focus is visible, on desktop and in the phone menu.
4. The book top bar on `/book/` pages two directories deep and on `/kfs/`
   package pages: links resolve and the bar never covers headings when a
   `#fragment` is opened.
5. Paper (the light accent) and Phosphor mode on every new component: text
   stays readable, nothing invisible.

---

### Task 1: Engine — multi-page mksite, menu, links, README, books bar

**Files:** modify `script/site/mksite.py`, `site/template.html`,
`site/style.css`, `site/site.js`, `src/system/kdos-doc/mkbook.py` (drop its
`site_line` once the bar replaces it), `script/book/template.html` /
`kfsrender.py` (only if the bar needs a hook), `.github/workflows/books.yml`
(header comment only, unless a step must change), `Makefile` help text;
create `site/menu.md`, `site/pages/` and `site/news/`.

**Interfaces (produced, used by every later task):**
- Page file: front matter `title`, `description`, optional `readme: N`
  (README order; home is `readme: 1`, download `readme: 2`), optional `date:
  YYYY-MM-DD` (news only). Slug = file name: `site/pages/faq.md` → `/faq/`;
  `site/news/v0.2.md` → `/news/v0.2/`; `/news/` index is generated, newest
  date first.
- Link target `page:<slug>[#id]` (`page:` alone = home, `page:news/v0.2`):
  site → relative URL of that page; README → `#id` when the target page is in
  README, else `https://kdos.dev/<slug>/[#id]`. Checked: page exists, id is a
  heading of it.
- Directive `::: include` with `file: ports/RELEASE` (shifts its headings
  down one level) for the v0.2 news page.
- Directive `::: books` (the two-cover band, facts from the books: parts and
  chapters of the KDOS book, phases and port pages of KDOS from Scratch) and
  `::: tiles` (feature tiles: `### Title`, `icon:`, `link: page:…`, one line).
- `site/menu.md`: groups `## Label` (a group with one item is a plain link)
  with `- [Text](page:…)` items; the source of the desktop menu, the phone
  menu, the footer and the books' bar.
- Books bar: mksite rewrites every HTML file under `OUT/book` and `OUT/kfs`
  to load `assets/bar.css` and carry the bar after `<body…>`; idempotent
  (running twice leaves one bar).
- Existing directives keep working; `home.md`'s current content is split into
  the pages as they stand, so Task 4 starts from real text.

- [ ] Split today's `home.md` into `home.md`, `pages/{download,tour,features,specs,books,faq,compare,press,build}.md`, `news/{v0.1,v0.2}.md` with placeholders where words are new.
- [ ] Implement multi-page render, `page:` links, README composition, news index, `include`, `books`, `tiles`, menu, books bar, per-page canonical/OG, sitemap listing every page.
- [ ] Template: retro-modern header with dropdowns (`<details>` groups, no-JS), phone menu, footer from menu, hero with a crossfading accent-shot frame (one `<img>` without JS).
- [ ] Update mksite's header comment (the format), developing.md, testing.md (sitecheck), books.yml header, CLAUDE.md's site row.
- [ ] Verify: `make site`; `make sitecheck`; `python3 -B src/system/kdos-doc/mkbook.py --html docs OUT/book --site https://kdos.dev/` then `python3 script/site/mksite.py --check --out OUT` exits 0 and every page exists; `bash testing/docscheck.sh`; `python3 testing/anchorcheck.py`.

### Task 2: Pixel art (parallel with 1)

**Files:** `site/art/genart.py`, `site/assets/art/*` (new files only, plus `art.tsv`, `inputs.tsv`).

- [ ] Add two book covers (`cover-book-<accent>.png`, `cover-kfs-<accent>.png`, every accent) and icons `pixel-faq`, `pixel-news`, `pixel-press`, `pixel-compare`, `pixel-books`, in the existing style.
- [ ] Verify: `python3 site/art/genart.py` regenerates byte-identical existing files; mksite's art input check passes.

### Task 3: Compare facts (parallel with 1)

**Files:** none in the tree; writes `~/.cache/kdos-portwork/site/compare.json`.

- [ ] For Arch, Void, Alpine, Gentoo, Fedora KDE as of 2026-11: init, C library, package manager and format, binary/source, release model, default desktop, whole-system rollback, each with a source URL from the distribution's own site; KDOS's column from the book and tree.

### Task 4: Bone hero shot (parallel with 1)

**Files:** `site/assets/shots/accent-bone{,-640}.webp`, `shots.tsv` (via `testing/siteshots.sh` if it can take one accent, else the same rig commands the accents run uses).

- [ ] Capture Bone with the Start menu and Konsole open, matching the other seven; verify size and composition against `accent-amber.webp`.

### Task 5: Words (after 1–4; four writers in parallel, each owns its files)

- home.md + books.md · download.md + faq.md · features.md + specs.md + compare.md · tour.md + press.md + build.md + news/*.md.
- [ ] Each page: newcomer-first, the book's plain style, every fact a `{{FACT}}` or checked against the book; `make site` passes.

### Task 6: Render, review, fix (loop until a round finds nothing)

- [ ] Render every page at 1440 and 390 px in Bone, Paper and Phosphor mode, with and without JS, plus `/book/` and `/kfs/` pages with the bar.
- [ ] Parallel reviewers: accuracy (tree and book), visual design, accessibility/no-JS/phone, newcomer copy, README on GitHub. One fixer applies verified findings; repeat.
- [ ] Final: `make check` subset — `make sitecheck`, docscheck, anchorcheck, booknav, kfscheck (mkbook/template touched).
