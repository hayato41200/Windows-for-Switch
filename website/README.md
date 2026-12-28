# Project site

Source of the project site (VitePress). English pages are in `docs/`, Japanese
pages in `docs/ja/`; change both together.

```
npm ci
npm run dev        # preview while editing
npm run build      # fails on broken links between pages
```

`.github/workflows/site.yml` builds the site for pull requests that touch it, and
publishes it to GitHub Pages when the change reaches `main`.
