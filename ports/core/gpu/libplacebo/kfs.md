## Notes

`-Dvulkan-registry` hands the generator the `vk.xml` of the vulkan-headers port, and the two must
be the same release. Its shaders are generated through `python3-jinja2` and its GL loader through
`python3-glad2`, since the release archive carries their submodules empty.
