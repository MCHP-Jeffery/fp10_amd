.. _rstprimer:

reStructuredText Primer
***********************

*reStructuredText (reST) is the default plaintext markup language used by both Docutils and Sphinx. Docutils provides
the basic reStructuredText syntax, while Sphinx extends this to support additional functionality.*

Sections
========

.. code-block:: rst

   HeadLine1 with overline, for parts
   ##################################

   HeadLine2 with overline, for chapters
   *************************************

   HeadLine3 for sections
   ======================

   HeadLine4 for subsections
   -------------------------

Result:

.. figure:: img/sections.png
   :width: 600px
   :name: section-header
   
   Section headers

Inline Markup
=============

One asterisk: for emphasis (italics)

.. code-block:: rst

   *text*

Result: *text*

Two asterisks: for strong emphasis (boldface)

.. code-block:: rst

   **text**

Result: **text**

backquotes: for code samples

.. code-block:: rst

   ``text``

Result: ``text``

HyperLink
=========

Use ` Link text <https://domain.invalid/> ` _ for inline web links.

.. code-block:: rst

   `Sphinx`_
   .. _Sphinx: https://www.sphinx-doc.org/en/master/

Result: `Sphinx`_

.. _Sphinx: https://www.sphinx-doc.org/en/master/

Images
======

.. code-block:: rst
   
   .. figure:: img/sections.png
      :width: 600px
      :name: section-header
   
   Section headers

Bulleted List
=============

.. code-block:: rst
   
    -  Bulleted list 1.
    -  Bulleted list 2.
    -  Bulleted list 3.
  
    #. Numbered list 1.
    #. Numbered list 2.
    #. Numbered list 3.

Result:

 -  Bulleted list 1.
 -  Bulleted list 2.
 -  Bulleted list 3.
  
 #. Numbered list 1.
 #. Numbered list 2.
 #. Numbered list 3.
 
Table
=====

.. code-block:: rst

   .. csv-table::
      :header: "Header 1", "Header 2", "Header 3"

       "body row 1, column 1 ", "column 2", "column 3"
       "body row 2, column 1 ", "column 2", "column 3"
       "body row 3, column 1 ", "column 2", "column 3"

Result:

.. csv-table::
   :header: "Header 1", "Header 2", "Header 3"

    "body row 1, column 1 ", "column 2", "column 3"
    "body row 2, column 1 ", "column 2", "column 3"
    "body row 3, column 1 ", "column 2", "column 3"

Code-Block
==========

.. code-block:: rst
   
   .. code-block:: bash
 
   echo 'export PATH=~/.local/bin:"$PATH"' >> ~/.bashrc
   source ~/.bashrc

Result:

.. code-block:: bash
 
   echo 'export PATH=~/.local/bin:"$PATH"' >> ~/.bashrc
   source ~/.bashrc

Use Notes and Warnings
======================

.. code-block:: rst
   
   .. note::
 
   This is note text

Result:

.. note::
 
   This is note text

.. code-block:: rst
   
   .. note::
 
   This is warning text 

Result:

.. warning::
 
   This is warning text 

