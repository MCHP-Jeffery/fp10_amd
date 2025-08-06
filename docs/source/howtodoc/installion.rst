.. _installation:

Getting Started
***************

Before you start `Sphinx`_ project, please install Python and pip first.

.. _Sphinx: https://www.sphinx-doc.org/en/master/

Create a New Virtual Environment
================================

.. note::

    It is easy to run into Python package incompatibilities when installing
    dependencies at a system or user level. 
    For this reason it is suggested to use `Python virtual environments`_.

.. _Python virtual environments: https://docs.python.org/3/library/venv.html

**Find a Proper Folder to Create a New Virtual Environment**

.. code-block:: batch

   > python -m venv sphinxenv
   > cd sphinxenv
   > cd Scripts
   > activate.bat

**Deactivate Virtual Environment**

.. code-block:: batch

   > deactivate.bat

Install Sphinx and Build Your First Project
===========================================

**Install Sphinx, Sphinx RTD Theme, and Sphinx Confluencebuilder**

.. code-block:: batch
   
   > pip install -U Sphinx
   > pip install sphinx-rtd-theme
   > pip install sphinxcontrib-confluencebuilder


**Switch to the Folder You Want to Operate and Create a Sphinx Project**

.. code-block:: batch
   
   > sphinx-quickstart

.. note:: You can press ``Enter`` to go with the default.

.. code-block:: batch

  > Separate source and build directories (y/n) [n]: y
  > Project name: Your project's name
  > Author name(s): Your name or your team's name
  > Project release []: 0.01
  > Project language [en]: Enter
   
**Building Documentation (HTML) with Sphinx**

::

  > make html

**Clean Build**

::

  > make clean

The documentation is generated under ``build\html`` directory.
Open the index.html ﬁle within the ``build\html`` directory
   
Publish to a Confluence Space
=============================

**Generate Confluence Personal Access Token**

#. Profile -> Settings

.. figure:: img/confluence_1.png
   :width: 300px
   :name: Profile-Settings
   
   Personal Settings

#. Settings -> Personal Access Tokens -> Create Token

.. figure:: img/confluence_2.png
   :width: 600px
   :name: Settings-Tokens
   
   Personal Access Tokens
   

Copy and Save the newly created token to ~/.confluence/PythonSphinx.key .

**Sphinx Settings for Confluence**

.. code-block:: python

   # -- Options for Sphinx Confluence Builder -----------------------------------
   # https://sphinxcontrib-confluencebuilder.readthedocs.io/en/stable/configuration/
 
   confluence_publish = True
   # space key can be got from
   # https://confluence.amd.com/display/CLIENTCOMMERCIAL/
   # In this case, CLIENTCOMMERCIAL is the space key
   confluence_space_key = 'CLIENTCOMMERCIAL' # or any other Space you wish to upload
   confluence_server_url = 'https://confluence.amd.com'
   confluence_publish_token = get_confluence_pat()
   confluence_parent_page = 'Sphinx' # or any other page you wish to submit under
   confluence_disable_ssl_validation = True
   confluence_publish_debug = True
   confluence_page_generation_notice = True
   confluence_page_hierarchy = True
   confluence_publish_postfix = f" - {project} v{release}"
   confluence_disable_autogen_title = True
   #confluence_publish_prefix= f" - {project} v{release}"
   #confluence_ignore_titlefix_on_index = True
   confluence_default_alignment = 'left'
   # confluence_cleanup_purge = True

**Publish Page To Confluence**

.. code-block:: batch

  > make confluence