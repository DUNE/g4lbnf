document$.subscribe(function () {
  const headerInner = document.querySelector(".md-header__inner");
  if (!headerInner || document.getElementById("header-pdf-btn")) return;

  const btn = document.createElement("a");
  btn.id = "header-pdf-btn";
  // Adjust path if deployed to a subpath, or use an absolute URL
  btn.href = "https://github.com/DUNE/g4lbnf/releases/download/latest-manual/g4lbnf-manual-latest.pdf"; 
  btn.setAttribute("download", "");
  btn.className = "md-header__button md-icon";
  btn.title = "Download PDF";
  btn.innerHTML = `
    <svg xmlns="http://w3.org" viewBox="0 0 24 24" width="24" height="24" fill="currentColor">
      <path d="M5 20h14v-2H5m14-9h-4V3H9v6H5l7 7 7-7Z"/>
    </svg>
  `;

  // Inserts the icon right before the search bar (or repository link)
  const search = headerInner.querySelector(".md-search");
  if (search) {
    headerInner.insertBefore(btn, search);
  } else {
    headerInner.appendChild(btn);
  }
});
