<script setup lang="ts">
import { withBase } from 'vitepress'

interface Card { icon: 'install' | 'console' | 'check' | 'help' | 'chip'; title: string; details: string; link: string }
defineProps<{
  badge: string; badgeLink: string
  title: string; lead: string
  primary: string; primaryLink: string
  secondary: string; secondaryLink: string
  heading: string; cards: Card[]
  note: string
}>()

// Simple line icons, 24x24.
const icons = {
  install: 'M12 4v11m0 0 4-4m-4 4-4-4M5 20h14',
  console: 'M8 6h8v12H8zM8 6H6a3 3 0 0 0-3 3v6a3 3 0 0 0 3 3h2M16 6h2a3 3 0 0 1 3 3v6a3 3 0 0 1-3 3h-2',
  check: 'M9 6h11M9 12h11M9 18h11M3.5 6l1 1 2-2M3.5 12l1 1 2-2M3.5 18l1 1 2-2',
  help: 'M12 21a9 9 0 1 0 0-18 9 9 0 0 0 0 18zM9.5 9.5a2.5 2.5 0 1 1 3.5 2.3c-.7.3-1 .8-1 1.7M12 16.8v.2',
  chip: 'M7 7h10v10H7zM10 10h4v4h-4zM9 7V4M15 7V4M9 20v-3M15 20v-3M7 9H4M7 15H4M20 9h-3M20 15h-3'
}
</script>

<template>
  <div class="home">
    <section class="hero">
      <img class="icon" :src="withBase('/icon.svg')" alt="" width="220" height="220">
      <div>
        <a class="badge" :href="withBase(badgeLink)">{{ badge }} →</a>
        <h1>{{ title }}</h1>
        <p class="lead">{{ lead }}</p>
        <p class="actions">
          <a class="primary" :href="withBase(primaryLink)">{{ primary }}</a>
          <a class="secondary" :href="secondaryLink">{{ secondary }} →</a>
        </p>
      </div>
    </section>
    <h2>{{ heading }}</h2>
    <div class="cards">
      <a v-for="c in cards" :key="c.link" class="card" :href="withBase(c.link)">
        <h3>
          <svg viewBox="0 0 24 24" aria-hidden="true"><path :d="icons[c.icon]" /></svg>
          {{ c.title }}
        </h3>
        <p>{{ c.details }}</p>
      </a>
    </div>
    <p class="note">{{ note }}</p>
  </div>
</template>

<style scoped>
.home { max-width: 1040px; margin: 0 auto; padding: 72px 32px 48px; }
.hero { display: flex; align-items: center; gap: 64px; margin-bottom: 72px; }
.icon { width: 220px; height: 220px; flex: none; }
.badge { display: inline-block; padding: 4px 14px; border-radius: 99px; font-size: 13px; color: var(--vp-c-text-2); background: var(--vp-c-default-soft); }
.badge:hover { color: var(--vp-c-text-1); }
h1 { margin: 20px 0 16px; font-size: 46px; line-height: 1.2; font-weight: 700; letter-spacing: -0.02em; }
.lead { font-size: 18px; line-height: 1.7; color: var(--vp-c-text-2); }
.actions { display: flex; flex-wrap: wrap; align-items: center; gap: 12px 24px; margin-top: 28px; font-weight: 600; }
.primary { padding: 10px 24px; border-radius: 99px; color: #fff; background: var(--vp-c-brand-3); }
.primary:hover { filter: brightness(1.12); }
.secondary:hover { color: var(--vp-c-brand-1); }
h2 { margin-bottom: 20px; font-size: 24px; font-weight: 700; }
.cards { display: grid; grid-template-columns: repeat(2, 1fr); gap: 16px; }
.card { padding: 22px 24px; border: 1px solid var(--vp-c-divider); border-radius: 22px; transition: border-color .2s; }
/* An odd last card fills its row. */
.card:last-child:nth-child(odd) { grid-column: 1 / -1; }
.card:hover { border-color: var(--vp-c-brand-1); }
.card h3 { display: flex; align-items: center; gap: 10px; font-size: 19px; font-weight: 700; }
.card svg { width: 22px; height: 22px; fill: none; stroke: currentColor; stroke-width: 1.8; stroke-linecap: round; stroke-linejoin: round; }
.card p { margin-top: 6px; font-size: 14px; line-height: 1.6; color: var(--vp-c-text-2); }
.note { margin-top: 56px; padding-top: 20px; border-top: 1px solid var(--vp-c-divider); font-size: 13px; line-height: 1.7; color: var(--vp-c-text-2); }
:lang(ja) h1, :lang(ja) .lead, :lang(ja) .card p { word-break: auto-phrase; }
@media (max-width: 720px) {
  .home { padding: 40px 24px 40px; }
  .hero { flex-direction: column; align-items: flex-start; gap: 28px; margin-bottom: 48px; }
  .icon { width: 120px; height: 120px; }
  h1 { font-size: 34px; }
  .lead { font-size: 16px; }
  .cards { grid-template-columns: 1fr; }
}
</style>
