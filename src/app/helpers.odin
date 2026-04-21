package app

when ODIN_DEBUG {
	populate_mock_data :: proc(state: ^State) {
		if len(state.collections) < 3 {
			users_reqs := make([dynamic]Request)
			append(
				&users_reqs,
				Request {
					id = "get-users",
					name = "List Users",
					method = .GET,
					url = "https://api.example.com/users",
				},
			)
			append(
				&users_reqs,
				Request {
					id = "post-user",
					name = "Create User",
					method = .POST,
					url = "https://api.example.com/users",
				},
			)
			append(
				&users_reqs,
				Request {
					id = "del-user",
					name = "Delete User",
					method = .DELETE,
					url = "https://api.example.com/users/:id",
				},
			)

			products_reqs := make([dynamic]Request)
			append(
				&products_reqs,
				Request {
					id = "get-products",
					name = "List Products",
					method = .GET,
					url = "https://api.example.com/products",
				},
			)
			append(
				&products_reqs,
				Request {
					id = "put-product",
					name = "Update Product",
					method = .PUT,
					url = "https://api.example.com/products/:id",
				},
			)
			append(
				&products_reqs,
				Request {
					id = "patch-product",
					name = "Patch Product",
					method = .PATCH,
					url = "https://api.example.com/products/:id",
				},
			)

			col1_folders := make([dynamic]Folder)
			append(&col1_folders, Folder{id = "users", name = "Users", requests = users_reqs})
			append(
				&col1_folders,
				Folder{id = "products", name = "Products", requests = products_reqs},
			)

			auth_reqs := make([dynamic]Request)
			append(
				&auth_reqs,
				Request {
					id = "login",
					name = "Login",
					method = .POST,
					url = "https://auth.example.com/login",
				},
			)
			append(
				&auth_reqs,
				Request {
					id = "logout",
					name = "Logout",
					method = .DELETE,
					url = "https://auth.example.com/logout",
				},
			)
			append(
				&auth_reqs,
				Request {
					id = "refresh",
					name = "Refresh Token",
					method = .POST,
					url = "https://auth.example.com/token/refresh",
				},
			)

			col2_folders := make([dynamic]Folder)
			append(&col2_folders, Folder{id = "auth", name = "Auth", requests = auth_reqs})

			append(
				&state.collections,
				Collection{id = "First", name = "My API", folders = col1_folders},
			)
			append(
				&state.collections,
				Collection{id = "Second", name = "Auth Service", folders = col2_folders},
			)
			append(&state.collections, Collection{id = "Third", name = "Empty Collection"})
		}
	}
}
