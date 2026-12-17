// Turns the pictures of geometry components (docs/images/geometry/<name>.png,
// made by ci/geometry-vis.sh) into 3D models that can be rotated. The model is
// <name>.wrl next to the picture and is only downloaded when asked for.
(function () {
  const X_ITE_URL = "https://cdn.jsdelivr.net/npm/x_ite@16.8.1/dist/x_ite.min.js";
  const PICTURES = 'img[src*="images/geometry/"][src$=".png"]';
  let x_ite;

  function loadX_ITE() {
    if (!x_ite) {
      x_ite = new Promise(function (resolve, reject) {
        const script = document.createElement("script");
        script.src = X_ITE_URL;
        script.onload = function () { resolve(window.X3D); };
        script.onerror = function () {
          x_ite = undefined;
          reject(new Error("Could not load " + X_ITE_URL));
        };
        document.head.appendChild(script);
      });
    }
    return x_ite;
  }

  function button(label, onClick) {
    const element = document.createElement("button");
    element.type = "button";
    element.className = "md-button geometry-viewer__button";
    element.textContent = label;
    element.addEventListener("click", onClick);
    return element;
  }

  function setup(picture) {
    const name = picture.alt || "geometry";
    const modelURL = picture.src.replace(/\.png$/, ".wrl");

    const viewer = document.createElement("figure");
    viewer.className = "geometry-viewer";
    const stage = document.createElement("div");
    stage.className = "geometry-viewer__stage";
    const controls = document.createElement("div");
    controls.className = "geometry-viewer__controls";
    const status = document.createElement("span");
    status.className = "geometry-viewer__status";

    // A paragraph holding only the picture is replaced as a whole
    const parent = picture.parentElement;
    const replaced = parent.tagName === "P" && parent.children.length === 1 &&
      !parent.textContent.trim() ? parent : picture;
    replaced.replaceWith(viewer);
    stage.appendChild(picture);
    viewer.append(stage, controls);

    // Without the files (docs built before the first CI run) nothing is shown
    const hide = function () { viewer.hidden = true; };
    if (picture.complete && !picture.naturalWidth) hide();
    picture.addEventListener("error", hide);

    const download = document.createElement("a");
    download.href = modelURL;
    download.download = "";
    download.className = "geometry-viewer__download";
    download.textContent = "Download VRML";

    const open = button("View 3D model", async function () {
      open.disabled = true;
      status.textContent = "Loading 3D model…";
      try {
        const X3D = await loadX_ITE();
        const canvas = document.createElement("x3d-canvas");
        canvas.setAttribute("splashScreen", "false");
        canvas.setAttribute("contextMenu", "false");
        canvas.setAttribute("notifications", "false");
        canvas.setAttribute("aria-label", "3D model of " + name);
        canvas.className = "geometry-viewer__canvas";
        canvas.hidden = true;
        stage.appendChild(canvas);

        const browser = canvas.browser;
        await browser.loadURL(new X3D.MFString(modelURL));
        const model = browser.currentScene.getNamedNode("MODEL");

        picture.hidden = true;
        canvas.hidden = false;
        status.textContent = "Drag to rotate, scroll to zoom, drag with the middle button to move";

        const cutaway = button("Show full model", function () {
          model.whichChoice = model.whichChoice === 1 ? 0 : 1;
          cutaway.textContent = model.whichChoice === 1 ? "Show full model" : "Show cutaway";
        });
        const reset = button("Reset view", function () {
          browser.firstViewpoint();
        });
        open.replaceWith(cutaway, reset);
      } catch (error) {
        console.error(error);
        stage.querySelectorAll("x3d-canvas").forEach(function (canvas) { canvas.remove(); });
        picture.hidden = false;
        status.textContent = "The 3D model could not be loaded.";
        open.disabled = false;
      }
    });

    controls.append(open, status, download);
  }

  document$.subscribe(function () {
    document.querySelectorAll(PICTURES).forEach(function (picture) {
      if (!picture.closest(".geometry-viewer")) setup(picture);
    });
  });
})();
