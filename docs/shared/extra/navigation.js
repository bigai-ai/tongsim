document.addEventListener("change", (event) => {
  const toggle = event.target;
  if (!toggle.matches("input.md-nav__toggle[id^='__nav_']")) return;

  const sidebar = toggle.closest(".md-sidebar--primary");
  const label = Array.from(toggle.labels).find((item) => item.matches(".md-nav__link"));
  if (!sidebar || !label) return;

  sidebar.querySelector(".ts-nav-selected")?.classList.remove("ts-nav-selected");
  label.classList.add("ts-nav-selected");
  sidebar.classList.add("ts-nav-has-selection");
});
