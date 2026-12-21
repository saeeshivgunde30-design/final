
const API_URL = "http://localhost:8080/api/items";

const filterButtons = document.querySelectorAll(".filter-btn");
const searchInput = document.getElementById("searchInput");
const noResults = document.getElementById("noResults");
const itemsContainer = document.querySelector(".items-container");

const modal = document.getElementById("itemModal");
const closeModal = document.getElementById("closeModal");

let allItems = [];
let currentFilter = "all";

// Fetch items from the C++ backend
async function loadItems() {
    try {
        const response = await fetch(API_URL);

        if (!response.ok) {
            throw new Error("Failed to fetch items");
        }

        allItems = await response.json();
        displayItems();

    } catch (error) {
        console.error("Error loading items:", error);

        itemsContainer.innerHTML =
            "<p>Unable to load items. Please try again later.</p>";
    }
}

// Display items as HTML cards
function displayItems() {
    const searchText = searchInput.value.toLowerCase();

    const filteredItems = allItems.filter(item => {
        const matchesCategory =
            currentFilter === "all" ||
            item.item_type === currentFilter;

        const matchesSearch =
            (item.item_name || "").toLowerCase().includes(searchText);

        return matchesCategory && matchesSearch;
    });

    itemsContainer.innerHTML = "";

    filteredItems.forEach(item => {
        const card = document.createElement("div");

        card.className = "item-card";
        card.dataset.type = item.item_type;
        card.dataset.description = item.description || "";
        card.dataset.location = item.location || "";
        card.dataset.date = item.item_date || "";
        card.dataset.time = item.item_time || "";
        card.dataset.contact = item.contact || "";
        card.dataset.comment = item.comments || "";

        const image = document.createElement("img");

        if (item.image_path) {
            image.src = item.image_path.startsWith("http")
                ? item.image_path
                : `http://localhost:8080/uploads/${item.image_path}`;
        } else {
            image.alt = "No image available";
        }

        image.alt = item.item_name || "Item";

        const heading = document.createElement("h3");
        heading.textContent = item.item_name || "Unnamed item";

        const status = document.createElement("span");
        status.className = `status ${item.item_type}`;
        status.textContent = (item.item_type || "").toUpperCase();

        const detailsLink = document.createElement("a");
        detailsLink.href = "#";
        detailsLink.className = "details-link";
        detailsLink.textContent = "View Details →";

        detailsLink.addEventListener("click", event => {
            event.preventDefault();
            openModal(card, image.src);
        });

        card.append(image, heading, status, detailsLink);
        itemsContainer.appendChild(card);
    });

    noResults.hidden = filteredItems.length !== 0;
}

// Open item details popup
function openModal(card, imageSource) {
    document.getElementById("modalImage").src = imageSource;
    document.getElementById("modalName").textContent =
        card.querySelector("h3").textContent;

    document.getElementById("modalDescription").textContent =
        card.dataset.description;

    document.getElementById("modalLocation").textContent =
        card.dataset.location;

    document.getElementById("modalDate").textContent =
        card.dataset.date;

    document.getElementById("modalContact").textContent =
        card.dataset.contact;

    document.getElementById("modalTime").textContent =
        card.dataset.time;

    document.getElementById("modalComment").textContent =
        card.dataset.comment;

    const statusElement = document.getElementById("modalStatus");

    statusElement.textContent = card.dataset.type.toUpperCase();
    statusElement.className = "status " + card.dataset.type;

    modal.style.display = "flex";
}

// Category filters
filterButtons.forEach(button => {
    button.addEventListener("click", () => {
        currentFilter = button.dataset.filter;

        filterButtons.forEach(btn => btn.classList.remove("active"));
        button.classList.add("active");

        displayItems();
    });
});

// Search
searchInput.addEventListener("input", displayItems);

// Close popup
closeModal.addEventListener("click", () => {
    modal.style.display = "none";
});

modal.addEventListener("click", event => {
    if (event.target === modal) {
        modal.style.display = "none";
    }
});

// Load items when page opens
loadItems();
