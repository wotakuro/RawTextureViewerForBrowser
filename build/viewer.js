function startViewer() {
    const file = document.getElementById("file");
    const open = document.getElementById("open");
    const preview = document.getElementById("preview");
    const hint = document.getElementById("hint");
    const mip = document.getElementById("mip");
    const flip = document.getElementById("flip");
    const save = document.getElementById("save");
    const name = document.getElementById("name");
    const info = document.getElementById("info");
    const status = document.getElementById("status");
    const loadingMessage = status.textContent;
    let data;
    let canvas;
    let request = 0;

    function clearPreview() {
        canvas?.remove();
        canvas = null;
        hint.hidden = false;
        preview.classList.add("empty");
        info.textContent = "";
        save.disabled = true;
    }

    function render() {
        clearPreview();
        status.textContent = "";
        try {
            const result = DecodeImage(data, null, { mip: mip.value, yflip: flip.checked });
            canvas = result.canvas;
            hint.hidden = true;
            preview.classList.remove("empty");
            preview.append(canvas);
            info.textContent = [result.format, canvas.width + " × " + canvas.height].join(" · ");
            save.disabled = false;
        } catch (error) {
            status.textContent = error.message;
        }
    }

    async function load(selected) {
        if (!selected) return;
        const id = ++request;
        clearPreview();
        data = null;
        name.textContent = selected.name;
        status.textContent = loadingMessage;
        mip.replaceChildren(new Option("0", 0));
        mip.disabled = flip.disabled = true;
        flip.checked = false;
        try {
            if (selected.size > _imgExtGetBufferSize()) throw new Error(textureMessage("The file exceeds 64 MiB.", "ファイルが64 MiBを超えています。"));
            const bytes = await selected.arrayBuffer();
            if (id !== request) return;
            data = bytes;
            render();
            const levels = _imgExtGetMipLevelNum();
            for (let i = 1; i < levels; i++) mip.add(new Option(i, i));
            mip.disabled = levels <= 1;
            flip.disabled = !levels;
        } catch (error) {
            if (id === request) status.textContent = error.message;
        }
    }

    open.disabled = false;
    status.textContent = "";
    open.onclick = () => file.click();
    file.onchange = () => {
        load(file.files[0]);
        file.value = "";
    };
    mip.onchange = flip.onchange = render;
    document.addEventListener("dragover", event => {
        event.preventDefault();
        preview.classList.add("drag");
    });
    document.addEventListener("dragleave", event => {
        if (!event.relatedTarget) preview.classList.remove("drag");
    });
    document.addEventListener("drop", event => {
        event.preventDefault();
        preview.classList.remove("drag");
        load(event.dataTransfer.files[0]);
    });
    save.onclick = () => {
        const filename = name.textContent.replace(/\.[^.]+$/, "") + "_mip" + mip.value + ".png";
        canvas.toBlob(blob => {
            if (!blob) {
                status.textContent = textureMessage("Could not create the PNG file.", "PNGを作成できませんでした。");
                return;
            }
            const link = document.createElement("a");
            link.download = filename;
            link.href = URL.createObjectURL(blob);
            link.click();
            setTimeout(() => URL.revokeObjectURL(link.href), 1000);
        }, "image/png");
    };
}
