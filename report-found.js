const foundItemForm = document.getElementById("foundItemForm");

foundItemForm.addEventListener("submit", async function(event) {
    event.preventDefault();

    const formData = new FormData();

    formData.append("item_type", "found");
    formData.append("item_name", document.getElementById("itemName").value);
    formData.append("category", document.getElementById("category").value);
    formData.append("description", document.getElementById("description").value);
    formData.append("item_date", document.getElementById("foundDate").value);
    formData.append("item_time", document.getElementById("foundTime").value);
    formData.append("location", document.getElementById("foundLocation").value);
    formData.append("contact", document.getElementById("contact").value);
    formData.append("comments", document.getElementById("comments").value);

    const image = document.getElementById("itemImage").files[0];

    if (image) {
        formData.append("image", image);
    }

    try {
        const response = await fetch("http://localhost:8080/api/items/upload", {
            method: "POST",
            body: formData
        });

        const result = await response.json();

        if (!response.ok) {
            throw new Error(result.message || "Submission failed");
        }

        alert("Found item reported successfully!");
        foundItemForm.reset();

    } catch (error) {
        console.error(error);
        alert("Could not submit item. Check whether the backend is running.");
    }
});