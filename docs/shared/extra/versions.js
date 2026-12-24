document.addEventListener("click", (event) => {
  document.querySelectorAll("[data-version-selector][open]").forEach((selector) => {
    if (!selector.contains(event.target)) selector.open = false;
  });
  const link = event.target.closest("[data-version-selector] a");
  if (link?.dataset.samePage === "true") {
    const target = new URL(link.href);
    target.hash = window.location.hash;
    link.href = target.href;
  }
});

document.addEventListener("keydown", (event) => {
  if (event.key !== "Escape") return;
  document.querySelectorAll("[data-version-selector][open]").forEach((selector) => {
    selector.open = false;
    selector.querySelector("summary").focus();
  });
});
