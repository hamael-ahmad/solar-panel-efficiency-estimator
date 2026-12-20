# Milestone 5 — Frontend foundation and design system

Milestone 4's approved decision record is preserved in MILESTONE_4_APPROVED.md.
Milestone 5 adds an independent static-web foundation on the development branch.
No existing C++ source, canonical dataset, original main branch or baseline tag
has been changed.

## Implemented

- Seven actual HTML pages with semantic document structure, unique titles,
  consistent navigation and footer, skip link, separate URLs and no-JS fallback.
- Internal relative links and HTML fetch-based navigation that preserves memory
  state, supports Back/Forward, aborts older requests, and gives loading/error
  feedback instead of leaving a blank page.
- Light and dark solar-themed palettes using semantic CSS variables. Dark mode
  starts from system preference; theme and three text sizes (100%, 112.5% and
  125%) can be changed for the current document session.
- Responsive grids, navigation menu, buttons, cards, notification panel, future
  form and scrollable table styles; visible focus, labels and reduced-motion CSS.
- Real downloads of the supplied monthly CSV from both data-related pages.
- Clear explanation of pending calculator/analysis/optimization/API/report work;
  no inactive buttons or fabricated energy numbers.
- No new runtime dependencies, backend, persistent browser storage or deployment.

The shared page shell uses an in-memory JavaScript module. A future page module
can subscribe to the `solar:pagechange` event for initialization, and extend the
state module with estimator inputs rather than duplicating state across pages.
Normal separate browser-tab navigation and refresh initialize a new session.

## Validation

Passed locally: six static/state test groups (seven page structures, links and
assets, CSV downloads and equality to the canonical data, Node syntax,
theme contrast, shared state for both starting themes). Tested foreground/
background pairs meet the 4.5:1 contrast threshold for normal text. This is not
a full WCAG 2.2 AA conformance audit.

The unchanged console builds; all three built-in engine tests and nineteen
existing regression tests passed.

Real-browser visual and interactive QA remains outstanding: Chromium's launcher
exists, but its executable is missing in this environment. The optional
Playwright suite is included for use wherever Chromium is installed; it has
not been executed successfully here. It covers direct pages, navigation,
history, appearance, viewport widths 320–1440px, download bytes, keyboard,
failure feedback and storage absence. No screenshots or visual verification are
claimed. Check the layouts with the actual browser locally.

## Boundary

Milestone 6 implements functional controls, page data flow, charts/interfaces
and visual refinement. Milestone 7 integrates actual data and mathematical
engines per the approved specification. Later milestones complete reporting,
end-to-end tests and GitHub Pages deployment. No hosting has been configured.
