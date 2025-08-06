# Configuration file for the Sphinx documentation builder.
#
# For the full list of built-in configuration values, see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html

# -- Project information -----------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#project-information

project = 'AMD Zephyr EC'
copyright = '2023, Advanced Micro Devices, Inc. All rights reserved.'
author = 'Advanced Micro Devices, Inc.'
# Revision of conf.py
release = '0.01'

# Revision of AMD Zephyr OS Embedded Controller User Guide
version = '0.01'

from pathlib import Path

# Helper function:
def get_confluence_pat( key_path = Path.home().joinpath(".confluence/PythonSphinx.key") ):
    """Method to obtain the personal access token used to publish to Confluence"""
    with open( key_path, 'r' ) as f:
        return f.readline()

# -- General configuration ---------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#general-configuration

extensions = [
    "sphinxcontrib.confluencebuilder",
]

templates_path = ['_templates']
exclude_patterns = ['_build', 'Thumbs.db', '.DS_Store']


# -- Options for HTML output -------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#options-for-html-output

html_theme = 'sphinx_rtd_theme'
html_theme_options = {
    "logo_only": False,
    "prev_next_buttons_location": None
}

html_title = "AMD Zephyr EC Documentation"
html_logo = "_static/AMD_Logo.svg"
html_static_path = ['_static']
html_show_sourcelink = False
html_show_sphinx = False

# -- Options for Sphinx Confluence Builder -----------------------------------
# https://sphinxcontrib-confluencebuilder.readthedocs.io/en/stable/configuration/
 
confluence_publish = True
confluence_space_key = 'CLIENTCOMMERCIAL' # or any other Space you wish to upload
confluence_server_url = 'https://confluence.amd.com'
confluence_publish_token = get_confluence_pat()
confluence_parent_page = 'AMD Zephyr EC User Guide' # or any other page you wish to submit under
confluence_disable_ssl_validation = True
confluence_publish_debug = True
confluence_page_generation_notice = True
confluence_page_hierarchy = True
confluence_global_labels = [
    'sphinx',
    'zephyr',
    'EC'
]
confluence_publish_postfix = f" - {project} v{release}"
confluence_disable_autogen_title = True
#confluence_publish_prefix= f" - {project} v{release}"
#confluence_ignore_titlefix_on_index = True
confluence_default_alignment = 'left'
# confluence_cleanup_purge = True
