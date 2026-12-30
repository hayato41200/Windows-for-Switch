import { defineConfig } from 'vitepress'

const uefi = 'https://github.com/hayato41200/Windows-for-Switch'
const drivers = 'https://github.com/hayato41200/Windows-for-Switch-Drivers'

export default defineConfig({
  title: 'Windows for Switch',
  base: '/Windows-for-Switch/',
  cleanUrls: true,
  head: [['link', { rel: 'icon', type: 'image/svg+xml', href: '/Windows-for-Switch/icon.svg' }]],
  locales: {
    root: {
      label: 'English',
      lang: 'en',
      description: 'Windows 11 on the original Nintendo Switch',
      themeConfig: {
        nav: [
          { text: 'Install', link: '/install' },
          { text: 'Compatibility', link: '/compatibility' },
          { text: 'Features', link: '/features' },
          { text: 'Help', link: '/faq' },
          { text: 'How it works', link: '/internals/boot' },
          { text: 'Download', link: `${drivers}/releases/latest` }
        ],
        sidebar: [
          { text: 'Getting started', items: [
            { text: 'Compatibility', link: '/compatibility' },
            { text: 'Installation', link: '/install' },
            { text: 'What works', link: '/features' }
          ] },
          { text: 'Using it', items: [{ text: 'UEFI settings screen', link: '/uefi-settings' }] },
          { text: 'Help', items: [{ text: 'Troubleshooting and FAQ', link: '/faq' }] },
          { text: 'How it works', items: [
            { text: 'From power-on to Windows', link: '/internals/boot' },
            { text: 'Drivers', link: '/internals/drivers' },
            { text: 'Drawing on the GPU', link: '/internals/gpu' }
          ] }
        ]
      }
    },
    ja: {
      label: '日本語',
      lang: 'ja',
      description: '初代 Nintendo Switch で Windows 11 を動かすプロジェクト',
      themeConfig: {
        nav: [
          { text: '導入', link: '/ja/install' },
          { text: '対応機種', link: '/ja/compatibility' },
          { text: 'できること', link: '/ja/features' },
          { text: '困ったとき', link: '/ja/faq' },
          { text: '仕組み', link: '/ja/internals/boot' },
          { text: 'ダウンロード', link: `${drivers}/releases/latest` }
        ],
        sidebar: [
          { text: 'はじめに', items: [
            { text: '対応機種', link: '/ja/compatibility' },
            { text: '導入ガイド', link: '/ja/install' },
            { text: 'できること', link: '/ja/features' }
          ] },
          { text: '使い方', items: [{ text: 'UEFI の設定画面', link: '/ja/uefi-settings' }] },
          { text: 'ヘルプ', items: [{ text: '困ったとき・よくある質問', link: '/ja/faq' }] },
          { text: '内部の仕組み', items: [
            { text: '起動の流れ', link: '/ja/internals/boot' },
            { text: 'ドライバーの仕組み', link: '/ja/internals/drivers' },
            { text: 'GPU で画面が出るまで', link: '/ja/internals/gpu' }
          ] }
        ],
        outline: { label: 'このページの内容' },
        docFooter: { prev: '前へ', next: '次へ' },
        darkModeSwitchLabel: '表示',
        lightModeSwitchTitle: '明るい表示にする',
        darkModeSwitchTitle: '暗い表示にする',
        sidebarMenuLabel: 'メニュー',
        returnToTopLabel: '上に戻る',
        langMenuLabel: '言語'
      }
    }
  },
  themeConfig: {
    logo: '/icon.svg',
    socialLinks: [{ icon: 'github', link: uefi }],
    search: {
      provider: 'local',
      options: {
        locales: { ja: { translations: {
          button: { buttonText: '検索', buttonAriaLabel: '検索' },
          modal: {
            noResultsText: '見つかりませんでした',
            resetButtonTitle: '消す',
            footer: { selectText: '開く', navigateText: '選ぶ', closeText: '閉じる' }
          }
        } } },
        miniSearch: { options: {
          // Japanese has no spaces between words: let the browser split them.
          tokenize: (text) => [...new Intl.Segmenter('ja', { granularity: 'word' }).segment(text)]
            .filter((s) => s.isWordLike).map((s) => s.segment)
        } }
      }
    }
  }
})
