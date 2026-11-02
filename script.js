(function () {
  'use strict';
  const config = window.PORTFOLIO_CONFIG || {};
  const name = String(config.displayName || '').trim();
  const github = String(config.githubUsername || '').trim().replace(/^@/, '');
  const email = String(config.email || '').trim();

  if (name) {
    document.querySelectorAll('[data-person-name]').forEach(el => el.textContent = name);
    document.querySelectorAll('[data-person-section]').forEach(el => { el.hidden = false; });
    document.title = document.title.replace('Computer Science Portfolio', name + ' | Computer Science Portfolio');
  }
  if (github && /^[a-z\d](?:[a-z\d-]{0,38})$/i.test(github)) {
    document.querySelectorAll('[data-repo]').forEach(link => {
      const repo = link.getAttribute('data-repo');
      if (/^[A-Za-z0-9._-]+$/.test(repo)) {
        link.href = `https://github.com/${github}/${repo}`;
        link.hidden = false;
        link.target = '_blank';
        link.rel = 'noopener noreferrer';
      }
    });
    document.querySelectorAll('[data-profile-link]').forEach(link => {
      link.href = `https://github.com/${github}`;
      link.hidden = false;
      link.target = '_blank';
      link.rel = 'noopener noreferrer';
    });
  }
  if (email && /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) {
    document.querySelectorAll('[data-contact-link]').forEach(link => {
      link.href = `mailto:${email}`;
      link.hidden = false;
    });
  }
  const year = document.querySelector('[data-year]');
  if (year) year.textContent = new Date().getFullYear();

  const mobileToggle = document.querySelector('.mobile-toggle');
  const nav = document.querySelector('.site-nav');
  if (mobileToggle && nav) {
    mobileToggle.addEventListener('click', () => {
      const open = nav.classList.toggle('open');
      mobileToggle.setAttribute('aria-expanded', String(open));
    });
    nav.querySelectorAll('a').forEach(link => link.addEventListener('click', () => {
      nav.classList.remove('open');
      mobileToggle.setAttribute('aria-expanded', 'false');
    }));
  }

  const buttons = document.querySelectorAll('[data-filter]');
  const projects = document.querySelectorAll('[data-type]');
  buttons.forEach(button => {
    button.addEventListener('click', () => {
      const filter = button.getAttribute('data-filter');
      buttons.forEach(btn => btn.setAttribute('aria-pressed', String(btn === button)));
      projects.forEach(project => {
        project.hidden = filter !== 'all' && !project.getAttribute('data-type').split(' ').includes(filter);
      });
    });
  });
})();
