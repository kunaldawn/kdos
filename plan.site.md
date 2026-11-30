# kdos.dev as the public homepage — design

## Intent

KDOS 0.2 goes public through DistroWatch, Reddit and YouTube. kdos.dev is the
first thing those visitors open, so it has to sell the distribution to someone
who has never heard of it in the first screen, and then let the curious go as
deep as they like. Today it is one 3,800-word page that leads with a spec
sheet and internals. It becomes a short, visual landing page with everything
else on its own pages, reached from a menu.

Success: a Reddit visitor understands what KDOS is and sees it in under five
seconds, can download it in one click, and the DistroWatch editor finds every
fact they need on one page.

## Decided by the user

- **Structure:** a landing page plus separate pages, under a top menu with
  dropdowns.
- **Hero:** a large framed screenshot of the real desktop that cycles through
  the eight accents, beside the headline and the Download button. The accent
  picker recolours the shot and the page.
- **Voice:** name first. "KDOS — Kool Desktop Operating System" is the
  headline, with a one-line pitch beneath.
- **Look:** retro-modern: a modern layout with large imagery, generous spacing
  and smooth transitions; the retro is in the details (Terminus headings, pixel
  art, 88x31 badges, dithered rules, a CRT glow on the hero frame, the Phosphor
  mode toggle).
- **README.md:** stays generated and checked (`make sitecheck`). It carries the
  landing text, the download and install steps and the docs links, set for
  GitHub; the deeper pages are linked on kdos.dev.
- **Extra pages:** FAQ, Press kit, News / release notes, How KDOS compares.
- **Community:** GitHub issues only. No forum, chat or subreddit links.
- **Video:** none for now; screenshots and the animated stills only.

## Pages and menu

| URL | Page | Holds |
|---|---|---|
| `/` | Home | hero; the badge strip; six feature tiles, one line each, linking into Features; a screenshot strip linking into Tour; the books band (below); a "Get KDOS" band (ISO size, what it needs, Download / Install guide / Verify); the latest release card linking to News; a docs teaser |
| `/download/` | Get KDOS | download, check it, what it needs, VM, USB, the live session, install, adding software, staying up to date (today's "Get KDOS" and "After installing") |
| `/tour/` | Tour | the full gallery in its groups, with captions, and a full-size viewer |
| `/features/` | Features | today's "What makes it different", one section each with a picture; the accents with the picker |
| `/specs/` | Spec sheet | the facts table (the DistroWatch fields), the `kdos version` terminal, status and limits |
| `/compare/` | How KDOS compares | a table against Arch, Void, Alpine, Gentoo and Fedora KDE (init, C library, package format, binary or source, release model, default desktop, rollback), then short prose drawn from the book's how-kdos-differs |
| `/faq/` | FAQ | short answers linking into the book: why musl, why no systemd, will my program run, hardware and firmware, VirtualBox, Secure Boot, how updates and rollback work, what a box is, live password, who makes it |
| `/news/`, `/news/v0.2/`, `/news/v0.1/` | News | one page per release from `site/news/<tag>.md`, whose front matter carries its date; the v0.2 page includes `ports/RELEASE`'s text rather than copying it, and v0.1's is a short page saying what that release was. Each links its GitHub release; the index lists them newest first. v0.2's date is the day it is published, written into its file after `make release-publish` |
| `/press/` | Press kit | the logo, banner and penguin in every accent, every screenshot full size, a 50-, 100- and 250-word description, the key facts, and how to reach the author: the GitHub issues page and the GitHub profile, no email |
| `/build/` | Build it yourself | today's "Build it yourself", "Help and contributing" and "Licence" |
| `/books/` | The books | the hub for the two books, KDOS's headline feature beside the look: two cover cards (pixel-art covers, one per book) saying what each is and who it is for; each book's parts and chapters, read from the books themselves; reading paths (new user, administrator, developer, building it from scratch) from the KDOS book's title page; *KDOS from Scratch* as a PDF; and that every installed machine carries the KDOS book (`kdos-doc`), offline |
| `/book/`, `/kfs/` | the two books | rendered as today, but they wear the kdos.dev top bar and menu, so a reader moves between site and books without a dead end; the books keep their own reading layout below it |

**The books are a first-class part of the site, not a docs link.** The menu
gives them their own entry; the hero's second button is "Read the books"; the
home page has a full band, "Everything written down", with the two covers, a
line each, the size of each (parts, chapters, pages of the PDF, read from the
books) and buttons into each. Features has a section on them, the FAQ points
into them, and the press kit names them as a reason KDOS is different.

Menu: **Get ▾** (Download · Install · Verify · What it needs) · **Tour** ·
**Features ▾** (Accents · Updates · Software · Security · Built from source ·
Spec sheet · How KDOS compares) · **Books ▾** (Both books · The KDOS book ·
KDOS from Scratch · KDOS from Scratch as PDF · FAQ) · **News** · **More ▾**
(Build it yourself · Press kit · GitHub) · the Phosphor toggle. On a phone it
folds into one menu with the same groups. The footer repeats every page.

## Constraints

- **Every number is read from the tree**, as mksite does today; a fact it
  cannot find stops the run. A release's date lives in its news file's front
  matter, not in `ports/RELEASE`, which installed machines read. Claims about other distributions on the compare
  page are the one exception, and each must be true of that distribution's
  current release (November 2026) and stated plainly enough to stay true.
- **Nothing loads from another site**: no fonts, scripts, embeds, analytics or
  cookies. The accent choice stays in the visitor's own browser.
- **Works without JavaScript.** Menus open from the keyboard and without a
  script; the hero shows one still when scripts are off.
- **Accessible:** WCAG AA contrast in all eight accents and in Phosphor mode;
  reduced motion stops the hero cycling and every transition; every picture
  has alt text (shots.tsv has it).
- **Phone first:** nothing scrolls sideways at 360 px; the hero shot stacks
  under the headline.
- **One source per word.** Each page is a Markdown file under `site/`;
  `make site` writes every page and README.md; `make sitecheck` fails while
  README.md differs, and every link target (page, anchor, book page, asset) is
  checked as today.
- **The deploy stays as it is:** `.github/workflows/books.yml` publishes
  `build/site`-style output at `/`, with 404.html, robots.txt and a sitemap
  listing every page; the book stubs at the site's root keep working.
- **The books' top bar** comes from one place shared with the site, so the
  menu cannot drift between the homepage, `/book/` (mkbook.py) and `/kfs/`
  (script/book/template.html); a book rendered without `--site` (the offline
  copy on every machine, the GitHub view) carries no site menu.
- **Docs in the same change:** developing.md, testing.md (sitecheck),
  books.yml's header, mksite.py's header and the CLAUDE.md map row describe the
  new layout. No history in any of them.
- **SEO and sharing:** every page has its own title, description, canonical
  URL and Open Graph card, so a Reddit or YouTube link shows a picture.

## Left to the builder

- The Markdown format for pages (front matter, directives, an internal link
  scheme such as `page:download#check-it`), within the subset both outputs carry.
- How README.md is assembled from the home and download sources, and how
  links to pages not in it become kdos.dev URLs.
- The menu markup and its no-script fallback.
- Whether the Bone shot in the hero cycle needs a new rig capture matching the
  other seven accent shots (Start menu and Konsole open); if so, capture it.
- New pixel art for the new pages from `site/art/genart.py`.
- The words of each page, in the book's plain style, checked against the book
  and the tree.

## Calls made without the user (check these)

- Menu groups and page set as in the table above; the "Build" page also holds
  Help and Licence.
- The compare page names Arch, Void, Alpine, Gentoo and Fedora KDE, and every
  claim about them is checked against their own sites before it ships.
- If the hero cycle lacks a Bone shot matching the other seven, it is captured
  on the rig from the release ISO.
- The site is built and reviewed locally now. It goes live only when you push
  to main, after the release is published.

## Not doing

- No video, no community channels beyond GitHub issues, no blog beyond release
  pages, no analytics, no web fonts from a CDN, no framework or build tool
  beyond mksite.py.
