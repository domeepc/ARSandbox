import adapter from '@sveltejs/adapter-static';
import { sveltekit } from '@sveltejs/kit/vite';
import { defineConfig } from 'vite';

export default defineConfig({
	plugins: [
		sveltekit({
			adapter: adapter({ fallback: '404.html' }),
			// GitHub Pages serves a project site under /<repo>; BASE_PATH is set by
			// the Pages workflow and left empty for local dev.
			paths: { base: process.env.BASE_PATH ?? '' }
		})
	],
	// The screenshots live in ../docs/images and are imported from there, so
	// the site never carries a second copy that drifts from the README's.
	server: { fs: { allow: ['..'] } }
});
